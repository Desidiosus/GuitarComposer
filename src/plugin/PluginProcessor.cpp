// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/PluginProcessor.h"

#include "plugin/EmbeddedData.h"
#include "plugin/state/InstrumentState.h"
#include "plugin/state/PluginState.h"
#include "plugin/state/SketchState.h"
#include "plugin/ui/MainEditor.h"

#if GUITARCOMPOSER_LAB
#include "plugin/lab/LabSettings.h"
#endif

#include <cstdint>
#include <memory>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

constexpr std::int32_t kMidiBufferBytes = 16384;
constexpr std::int32_t kMidiChannelCount = 16;

} // namespace

GuitarComposerProcessor::GuitarComposerProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      state_(makeDefaultState())
{
#if GUITARCOMPOSER_LAB
    labSettings_ = makeDefaultLabSettings();
#endif
    userSettings_->addListener(*this);
}

GuitarComposerProcessor::~GuitarComposerProcessor()
{
    userSettings_->removeListener(*this);
}

void GuitarComposerProcessor::prepareToPlay(const double sampleRate, std::int32_t)
{
    player_.prepare(sampleRate);
    synth_.prepare(sampleRate);
    generated_.ensureSize(kMidiBufferBytes);
    synthInput_.ensureSize(kMidiBufferBytes);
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

    updateTempoFromHost();
    trackInputNotes(midi);

    generated_.clear();
    const bool panicNow = panicRequested_.exchange(false);
    if (panicNow)
    {
        player_.requestStop();
        releaseHeldNotes();
    }

    player_.process(generated_, buffer.getNumSamples(), currentBpm_.load());

    if (panicNow)
    {
        emitPanic(generated_);
    }

    renderPreview(buffer, midi);
    midi.addEvents(generated_, 0, -1, 0);
}

void GuitarComposerProcessor::updateTempoFromHost()
{
    if (const auto* head = getPlayHead())
    {
        if (const auto position = head->getPosition())
        {
            if (const auto bpm = position->getBpm())
            {
                currentBpm_.store(*bpm);
            }
        }
    }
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

    synthInput_.clear();
    synthInput_.addEvents(midi, 0, -1, 0);
    synthInput_.addEvents(generated_, 0, -1, 0);
    synth_.render(buffer, synthInput_);
}

void GuitarComposerProcessor::trackInputNotes(const juce::MidiBuffer& midi)
{
    for (const auto metadata : midi)
    {
        const auto message = metadata.getMessage();
        if (message.isAllNotesOff() || message.isAllSoundOff())
        {
            releaseHeldNotes();
            continue;
        }
        if (!message.isNoteOnOrOff())
        {
            continue;
        }

        const auto note = static_cast<std::uint32_t>(message.getNoteNumber());
        const auto bit = std::uint64_t{1} << (note % kNotesPerHeldWord);
        auto& word = heldNotes_[note / kNotesPerHeldWord];
        if (message.isNoteOn())
        {
            word.fetch_or(bit);
        }
        else
        {
            word.fetch_and(~bit);
        }
    }
}

void GuitarComposerProcessor::releaseHeldNotes()
{
    for (auto& word : heldNotes_)
    {
        word.store(0);
    }
}

void GuitarComposerProcessor::emitPanic(juce::MidiBuffer& output)
{
    for (std::int32_t channel = 1; channel <= kMidiChannelCount; ++channel)
    {
        output.addEvent(juce::MidiMessage::allNotesOff(channel), 0);
        output.addEvent(juce::MidiMessage::allSoundOff(channel), 0);
    }
    synth_.allNotesOff();
}

std::array<bool, theory::kMidiNoteCount> GuitarComposerProcessor::heldInputNotes() const
{
    std::array<bool, theory::kMidiNoteCount> result{};
    for (std::size_t note = 0; note < result.size(); ++note)
    {
        result[note] = (heldNotes_[note / kNotesPerHeldWord].load() >> (note % kNotesPerHeldWord)) & 1u;
    }
    return result;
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

void GuitarComposerProcessor::updateState(const std::function<void(juce::ValueTree&)>& change)
{
    const juce::ScopedLock lock(stateLock_);
    change(state_);
}

void GuitarComposerProcessor::updateInstrument(const std::function<void(juce::ValueTree&)>& change)
{
    updateState(
        [&change](const juce::ValueTree& s)
        {
            auto instrument = s.getChildWithName(ids::kInstrument);
            change(instrument);
        });
}

void GuitarComposerProcessor::setPreviewSoundEnabled(bool enabled)
{
    previewSound_.store(enabled);
    updateState([enabled](juce::ValueTree& s) { s.setProperty(ids::kPreviewSound, enabled, nullptr); });
}

guitar::Profile GuitarComposerProcessor::profileWith(const HandSettings& hand) const
{
    const juce::ScopedLock lock(stateLock_);
    return profileFrom(state_.getChildWithName(ids::kInstrument), hand, embeddedTunings());
}

void GuitarComposerProcessor::setTuning(const guitar::Tuning& tuning)
{
    updateInstrument([&tuning](juce::ValueTree& instrument) { storeTuning(instrument, tuning); });
    sendSynchronousChangeMessage();
}

void GuitarComposerProcessor::setCapo(const std::int32_t capo)
{
    updateInstrument([capo](juce::ValueTree& instrument) { storeCapo(instrument, capo); });
    sendSynchronousChangeMessage();
}

guitar::Setup GuitarComposerProcessor::guitarSetup() const
{
    auto [hand, known] = userSettings_->read([](const UserSettings& settings)
                                             { return std::pair(settings.hand, settings.knownShapes); });
    return guitar::Setup{.profile = profileWith(hand), .known = std::move(known), .library = &embeddedData().shapes};
}

guitar::Profile GuitarComposerProcessor::guitarProfile() const
{
    return profileWith(userSettings_->read([](const UserSettings& settings) { return settings.hand; }));
}

theory::DisplayOptions GuitarComposerProcessor::displayOptions() const
{
    return displayOptionsOf(userSettings_->read([](const UserSettings& settings) { return settings.chordNames; }));
}

void GuitarComposerProcessor::userSettingsChanged()
{
    sendChangeMessage();
}

sketch::Sketch GuitarComposerProcessor::sketch() const
{
    const juce::ScopedLock lock(stateLock_);
    return history_.sketch();
}

void GuitarComposerProcessor::changeHistory(const std::function<bool(sketch::History&)>& change)
{
    bool changed = false;
    {
        const juce::ScopedLock lock(stateLock_);
        changed = change(history_);
    }
    if (changed)
    {
        sendChangeMessage();
    }
}

void GuitarComposerProcessor::editSketch(const std::string_view stepName,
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

void GuitarComposerProcessor::undo()
{
    changeHistory([](sketch::History& history) { return history.undo(); });
}

void GuitarComposerProcessor::redo()
{
    changeHistory([](sketch::History& history) { return history.redo(); });
}

sketch::StepNames GuitarComposerProcessor::stepNames() const
{
    const juce::ScopedLock lock(stateLock_);
    return history_.stepNames();
}

void GuitarComposerProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    std::unique_ptr<juce::XmlElement> xml;
    sketch::Sketch sketch;
    {
        const juce::ScopedLock lock(stateLock_);
        xml = state_.createXml();
        sketch = history_.sketch();
    }
    if (xml != nullptr)
    {
        xml->addChildElement(sketchTree(sketch).createXml().release());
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

    const auto restored = restoreState(*xml, embeddedTunings());
    if (!restored)
    {
        return;
    }

    {
        const auto* savedSketch = xml->getChildByName(ids::sketch::kSketch.toString());
        auto restoredSketch = restoreSketch(
            savedSketch != nullptr ? juce::ValueTree::fromXml(*savedSketch) : juce::ValueTree{}, embeddedCatalogue());
        const juce::ScopedLock lock(stateLock_);
        state_ = *restored;
        history_.reset(std::move(restoredSketch));
        previewSound_.store(state_.getProperty(ids::kPreviewSound, true));
    }
    sendChangeMessage();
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
