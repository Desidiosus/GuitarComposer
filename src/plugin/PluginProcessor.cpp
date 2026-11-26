// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/PluginProcessor.h"

#include "plugin/EmbeddedData.h"
#include "plugin/midi/MidiClip.h"
#include "plugin/state/InstrumentState.h"
#include "plugin/state/PluginState.h"
#include "plugin/ui/MainEditor.h"

#if GUITARCOMPOSER_LAB
#include "plugin/lab/LabSettings.h"
#endif

#include <cstdint>
#include <memory>
#include <optional>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kUpkeepPerSecond = 10;
// Room for a dense block of notes from one source without the audio thread growing its buffer.
constexpr std::int32_t kMidiBufferBytes = 4096;

std::optional<double> toStd(const juce::Optional<double>& value)
{
    return value ? std::optional<double>{*value} : std::nullopt;
}

} // namespace

GuitarComposerProcessor::GuitarComposerProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
#if GUITARCOMPOSER_LAB
    labSettings_ = makeDefaultLabSettings();
#endif
    userSettings_->addListener(*this);
    publishOpenSection();
    upkeep_.startTimerHz(kUpkeepPerSecond);
}

GuitarComposerProcessor::~GuitarComposerProcessor()
{
    userSettings_->removeListener(*this);
}

void GuitarComposerProcessor::prepareToPlay(const double sampleRate, std::int32_t)
{
    player_.prepare(sampleRate);
    sectionPlayer_.prepare(sampleRate);
    synth_.prepare(sampleRate);
    for (auto* buffer : {&inputMidi_, &sectionMidi_, &auditionMidi_})
    {
        buffer->ensureSize(kMidiBufferBytes);
    }
}

bool GuitarComposerProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return output == juce::AudioChannelSet::stereo() || output == juce::AudioChannelSet::mono();
}

void GuitarComposerProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    processCalls_.fetch_add(1, std::memory_order_relaxed);

    const auto transport = readHostPosition();
    heldNotes_.track(midi);
    inputMidi_.clear();
    inputMidi_.swapWith(midi);
    sectionMidi_.clear();
    auditionMidi_.clear();

    if (panicRequested_.exchange(false))
    {
        player_.requestStop();
        sectionPlayer_.requestStop();
        heldNotes_.releaseAll();
        noteMerge_.panic(midi);
        synth_.allNotesOff();
    }

    sectionPlayer_.process(sectionMidi_, buffer.getNumSamples(), transport, loopSection_.load());
    player_.process(auditionMidi_, buffer.getNumSamples(), transport.bpm);
    noteMerge_.merge(inputMidi_, sectionMidi_, auditionMidi_, midi);

    renderPreview(buffer, midi);
}

HostTransport GuitarComposerProcessor::readHostPosition()
{
    const auto* head = getPlayHead();
    if (head == nullptr)
    {
        return {.bpm = playbackTempo()};
    }
    const auto position = head->getPosition();
    if (!position)
    {
        return {.bpm = playbackTempo()};
    }
    if (const auto bpm = position->getBpm())
    {
        currentBpm_.store(*bpm);
    }
    if (const auto signature = position->getTimeSignature())
    {
        hostSignature_.store({.numerator = signature->numerator, .denominator = signature->denominator});
    }

    std::optional<double> loopStartPpq;
    if (position->getIsLooping())
    {
        if (const auto loop = position->getLoopPoints())
        {
            loopStartPpq = loop->ppqStart;
        }
    }
    return {.playing = position->getIsPlaying(),
            .ppq = toStd(position->getPpqPosition()),
            .barStartPpq = toStd(position->getPpqPositionOfLastBarStart()),
            .loopStartPpq = loopStartPpq,
            .bpm = playbackTempo(),
            .signature = signatureOf(hostSignature_.load())};
}

void GuitarComposerProcessor::renderPreview(juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi)
{
    const bool previewNow = previewSound_.load();
    if (previewNow != previewWasOn_)
    {
        synth_.allNotesOff();
        previewWasOn_ = previewNow;
    }
    if (!previewNow)
    {
        return;
    }

    synth_.render(buffer, midi);
}

void GuitarComposerProcessor::audition(const MidiClip& clip)
{
    player_.publish(makeAuditionSnapshot(clip));
}

void GuitarComposerProcessor::stopAudition()
{
    player_.requestStop();
}

void GuitarComposerProcessor::panic()
{
    panicRequested_.store(true);
}

void GuitarComposerProcessor::collectGarbage()
{
    player_.collectGarbage();
    sectionPlayer_.collectGarbage();
}

void GuitarComposerProcessor::checkHostMeter()
{
    const auto signature = hostSignature_.load();
    if (signature != reportedSignature_)
    {
        reportedSignature_ = signature;
        publishOpenSection();
        notifyListeners();
    }
}

#if GUITARCOMPOSER_LAB
void GuitarComposerProcessor::readLabSettings(const std::function<void(const juce::ValueTree&)>& read) const
{
    const juce::ScopedLock lock(stateLock_);
    read(labSettings_);
}

void GuitarComposerProcessor::updateLabSettings(const std::function<void(juce::ValueTree&)>& change)
{
    const juce::ScopedLock lock(stateLock_);
    change(labSettings_);
}
#endif

guitar::Profile GuitarComposerProcessor::profileWith(const HandSettings& hand) const
{
    const juce::ScopedLock lock(stateLock_);
    return profileFrom(instrument_, hand);
}

void GuitarComposerProcessor::setTuning(const guitar::Tuning& tuning)
{
    setInstrument([&tuning](const SongInstrument& instrument) { return instrument.withTuning(tuning); });
}

void GuitarComposerProcessor::setCapo(const std::int32_t capo)
{
    setInstrument([capo](const SongInstrument& instrument) { return instrument.withCapo(capo); });
}

void GuitarComposerProcessor::setInstrument(const std::function<SongInstrument(const SongInstrument&)>& change)
{
    changeSaved(
        [&]
        {
            const auto old = std::exchange(instrument_, change(instrument_));
            return old != instrument_;
        });
    notifyListenersNow();
}

guitar::Setup GuitarComposerProcessor::guitarSetup() const
{
    auto [hand, known] = userSettings_->read([](const UserSettings& settings)
                                             { return std::pair(settings.hand, settings.knownShapes); });
    return guitar::Setup{.profile = profileWith(hand), .known = std::move(known), .library = &embeddedData().shapes};
}

theory::DisplayOptions GuitarComposerProcessor::displayOptions() const
{
    return displayOptionsOf(userSettings_->read([](const UserSettings& settings) { return settings.chordNames; }));
}

void GuitarComposerProcessor::userSettingsChanged()
{
    notifyListeners();
}

void GuitarComposerProcessor::notifyListeners()
{
    ++changes_;
    sendChangeMessage();
}

void GuitarComposerProcessor::notifyListenersNow()
{
    ++changes_;
    sendSynchronousChangeMessage();
}

std::shared_ptr<const sketch::Sketch> GuitarComposerProcessor::sketch() const
{
    const juce::ScopedLock lock(stateLock_);
    return history_.shared();
}

void GuitarComposerProcessor::changeHistory(const std::function<bool(sketch::History&)>& change)
{
    bool changed = false;
    bool settled = false;
    {
        const juce::ScopedLock lock(stateLock_);
        changed = change(history_);
        settled = !history_.inGesture();
    }
    if (changed)
    {
        // A gesture changes the sketch on every mouse move, so the host hears once when it ends.
        if (settled)
        {
            markProjectChanged();
        }
        publishOpenSection();
        notifyListeners();
    }
}

void GuitarComposerProcessor::editSketchWith(const std::string_view stepName,
                                             const std::function<void(sketch::Sketch&)>& change)
{
    changeHistory([stepName, &change](sketch::History& history) { return history.edit(stepName, change); });
}

void GuitarComposerProcessor::beginSketchGesture(const std::string_view stepName)
{
    const juce::ScopedLock lock(stateLock_);
    history_.beginGesture(stepName);
}

void GuitarComposerProcessor::endSketchGesture()
{
    changeHistory([](sketch::History& history) { return history.endGesture(); });
}

std::optional<sketch::ChangedSection> GuitarComposerProcessor::undo()
{
    return travelHistory([](sketch::History& history) { return history.undo(); });
}

std::optional<sketch::ChangedSection> GuitarComposerProcessor::redo()
{
    return travelHistory([](sketch::History& history) { return history.redo(); });
}

std::optional<sketch::ChangedSection>
GuitarComposerProcessor::travelHistory(const std::function<std::optional<sketch::Travelled>(sketch::History&)>& travel)
{
    std::optional<sketch::ChangedSection> changed;
    changeHistory(
        [&travel, &changed](sketch::History& history)
        {
            const auto travelled = travel(history);
            changed = travelled ? travelled->section : std::nullopt;
            return travelled.has_value();
        });
    return changed;
}

sketch::StepNames GuitarComposerProcessor::stepNames() const
{
    const juce::ScopedLock lock(stateLock_);
    return history_.stepNames();
}

sketch::SectionId GuitarComposerProcessor::openSection() const
{
    const juce::ScopedLock lock(stateLock_);
    return openSection_;
}

void GuitarComposerProcessor::setOpenSection(const sketch::SectionId id)
{
    {
        const juce::ScopedLock lock(stateLock_);
        if (std::exchange(openSection_, id) == id)
        {
            return;
        }
    }
    publishOpenSection();
}

void GuitarComposerProcessor::setLoopSection(const bool loop)
{
    if (loopSection_.exchange(loop) != loop)
    {
        markProjectChanged();
    }
}

void GuitarComposerProcessor::publishOpenSection()
{
    const auto meter = songMeter();
    const juce::ScopedLock lock(stateLock_);
    const auto& sketch = history_.sketch();
    // Undo and delete remove the open section before the view opens the next one.
    // Until then, keep playing the old section, or the first one would sound for a moment.
    std::optional<SectionTimeline> timeline;
    if (const auto open = sketch::indexOf(sketch, openSection_))
    {
        timeline = sectionTimeline(sketch.sections[*open], meter);
    }
    else if (!publishedTimeline_ && !sketch.sections.empty())
    {
        timeline = sectionTimeline(sketch.sections.front(), meter);
    }
    if (!timeline || timeline == publishedTimeline_)
    {
        return;
    }
    sectionPlayer_.publish(*timeline);
    publishedTimeline_ = std::move(timeline);
}

ScaleColour GuitarComposerProcessor::scaleColour() const
{
    const juce::ScopedLock lock(stateLock_);
    return scaleColour_;
}

void GuitarComposerProcessor::setScaleColour(const ScaleColour colour)
{
    changeSaved([&] { return std::exchange(scaleColour_, colour) != colour; });
}

void GuitarComposerProcessor::setPreviewSoundEnabled(const bool enabled)
{
    if (previewSound_.exchange(enabled) != enabled)
    {
        markProjectChanged();
    }
}

void GuitarComposerProcessor::changeSaved(const std::function<bool()>& change)
{
    bool changed = false;
    {
        const juce::ScopedLock lock(stateLock_);
        changed = change();
    }
    if (changed)
    {
        markProjectChanged();
    }
}

void GuitarComposerProcessor::markProjectChanged()
{
    updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
}

void GuitarComposerProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    PluginState state;
    {
        const juce::ScopedLock lock(stateLock_);
        state.previewSound = previewSound_.load();
        state.instrument = instrument_;
        state.sketch = history_.sketch();
        state.openSection = openSection_;
        state.scaleColour = scaleColour_;
        state.loopSection = loopSection_.load();
    }
    if (const auto xml = stateXml(state); xml != nullptr)
    {
        copyXmlToBinary(*xml, destination);
    }
}

void GuitarComposerProcessor::setStateInformation(const void* data, const std::int32_t size)
{
    const auto xml = getXmlFromBinary(data, size);
    if (xml == nullptr)
    {
        return;
    }

    auto restored = restoreState(*xml, embeddedTunings(), embeddedCatalogue());
    if (!restored)
    {
        return;
    }

    {
        const juce::ScopedLock lock(stateLock_);
        instrument_ = restored->instrument;
        history_.reset(std::move(restored->sketch));
        openSection_ = restored->openSection;
        publishedTimeline_.reset();
        scaleColour_ = restored->scaleColour;
        previewSound_.store(restored->previewSound);
        loopSection_.store(restored->loopSection);
    }
    publishOpenSection();
    notifyListeners();
}

juce::String GuitarComposerProcessor::formatName() const
{
    if (is_clap)
    {
        return "CLAP";
    }
    return getWrapperTypeDescription(wrapperType);
}

juce::AudioProcessorEditor* GuitarComposerProcessor::createEditor()
{
    return new MainEditor(*this);
}

} // namespace guitarcomposer::plugin

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new guitarcomposer::plugin::GuitarComposerProcessor();
}
