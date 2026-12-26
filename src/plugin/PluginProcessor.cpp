// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/PluginProcessor.h"

#include "engine/math/FloatCompare.h"
#include "engine/session/Recording.h"
#include "plugin/EmbeddedData.h"
#include "plugin/audio/InternalTransport.h"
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
#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kHousekeepingIntervalMs = 100;
// Space for a dense block of notes from one source without the audio thread growing its buffer.
constexpr std::int32_t kMidiBufferBytes = 4096;

std::optional<double> toStd(const juce::Optional<double>& value)
{
    return value ? std::optional{*value} : std::nullopt;
}

} // namespace

GuitarComposerProcessor::GuitarComposerProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
#if GUITARCOMPOSER_LAB
    labSettings_ = makeDefaultLabSettings();
#endif
    userSettings_->addListener(*this);
    applyState(newProjectState());
    housekeepingTimer_.startTimer(kHousekeepingIntervalMs);
}

GuitarComposerProcessor::~GuitarComposerProcessor()
{
    userSettings_->removeListener(*this);
}

void GuitarComposerProcessor::prepareToPlay(const double sampleRate, std::int32_t)
{
    auditionPlayer_.prepare(sampleRate);
    sectionPlayer_.prepare(sampleRate);
    synth_.prepare(sampleRate);
    recorder_.prepare(sampleRate);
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
    recorder_.process(midi, buffer.getNumSamples(), transport.bpm);
    inputMidi_.clear();
    inputMidi_.swapWith(midi);
    sectionMidi_.clear();
    auditionMidi_.clear();

    if (panicRequested_.exchange(false))
    {
        auditionPlayer_.requestStop();
        sectionPlayer_.requestStop();
        heldNotes_.releaseAll();
        recorder_.endHeldNotes();
        noteMerge_.panic(midi);
        synth_.allNotesOff();
    }

    sectionPlayer_.process(sectionMidi_, buffer.getNumSamples(), transport, loopSection_.load());
    auditionPlayer_.process(auditionMidi_, buffer.getNumSamples(), transport.bpm);
    noteMerge_.merge(inputMidi_, sectionMidi_, auditionMidi_, midi);

    renderPreview(buffer, midi);
}

HostTransport GuitarComposerProcessor::readHostPosition()
{
    return followedTransport(readDawPosition(), followHost_.load(), internalBpm_.load());
}

HostTransport GuitarComposerProcessor::readDawPosition()
{
    const auto* head = getPlayHead();
    if (head == nullptr)
    {
        return {.bpm = dawTempo()};
    }
    const auto position = head->getPosition();
    if (!position)
    {
        return {.bpm = dawTempo()};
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
            .bpm = dawTempo(),
            .signature = signatureOf(hostSignature_.load())};
}

double GuitarComposerProcessor::dawTempo() const
{
    return playbackBpm(currentBpm_.load());
}

double GuitarComposerProcessor::playbackTempo() const
{
    return followHost_.load() ? dawTempo() : internalBpm_.load();
}

theory::TimeSignature GuitarComposerProcessor::songSignature() const
{
    return signatureOf(followHost_.load() ? hostSignature_.load() : internalSignature_.load());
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

AuditionId GuitarComposerProcessor::audition(const MidiClip& clip)
{
    return auditionPlayer_.publish(makeAuditionSnapshot(clip));
}

void GuitarComposerProcessor::stopAudition()
{
    auditionPlayer_.requestStop();
}

void GuitarComposerProcessor::panic()
{
    panicRequested_.store(true);
}

void GuitarComposerProcessor::collectGarbage()
{
    auditionPlayer_.collectGarbage();
    sectionPlayer_.collectGarbage();
}

void GuitarComposerProcessor::startRecording()
{
    {
        const juce::ScopedLock lock(stateLock_);
        recorder_.start();
    }
    notifyListeners();
}

void GuitarComposerProcessor::stopRecording()
{
    changeProject([this](Project& project) { return project.addTake(recorder_.stop(), songMeter()); });
    notifyListeners();
}

void GuitarComposerProcessor::collectPlayedNotes()
{
    if (!isRecording())
    {
        return;
    }
    bool changed = false;
    {
        const juce::ScopedLock lock(stateLock_);
        changed = recorder_.collectPlayedNotes();
    }
    if (changed)
    {
        // The user may save during a take, so the host needs to hear about the notes played after the save.
        markProjectChanged();
        notifyListeners();
    }
}

std::vector<analysis::NoteEvent> GuitarComposerProcessor::recordedNotesWithCurrentTake() const
{
    const juce::ScopedLock lock(stateLock_);
    auto notes = project_.session().recordedNotes;
    session::appendTake(notes, recorder_.currentTake(), songMeter());
    return notes;
}

void GuitarComposerProcessor::checkSongMeter()
{
    if (const auto signature = songSignature(); signature != reportedSignature_)
    {
        reportedSignature_ = signature;
        publishCurrentSection();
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

guitar::VoicingSetup GuitarComposerProcessor::guitarSetup() const
{
    auto [hand, known] = userSettings_->read([](const UserSettings& settings)
                                             { return std::pair(settings.hand, settings.knownShapes); });
    return guitar::VoicingSetup{.profile = profileWith(hand),
                                .known = std::move(known),
                                .library = &embeddedData().shapes,
                                .commonShapes = &embeddedData().commonShapes};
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

std::shared_ptr<const session::Session> GuitarComposerProcessor::session() const
{
    const juce::ScopedLock lock(stateLock_);
    return project_.shared();
}

void GuitarComposerProcessor::changeProject(const std::function<bool(Project&)>& change)
{
    bool changed = false;
    bool settled = false;
    {
        const juce::ScopedLock lock(stateLock_);
        changed = change(project_);
        settled = !project_.inTransaction();
    }
    if (changed)
    {
        // A transaction changes the session on every mouse move, so the host hears once when it ends.
        if (settled)
        {
            markProjectChanged();
        }
        publishCurrentSection();
        notifyListeners();
    }
}

void GuitarComposerProcessor::editSessionWith(const std::string_view stepName,
                                              const std::function<void(session::Session&)>& change)
{
    changeProject([stepName, &change](Project& project) { return project.edit(stepName, change); });
}

void GuitarComposerProcessor::beginSessionTransaction(const std::string_view stepName)
{
    const juce::ScopedLock lock(stateLock_);
    project_.beginTransaction(stepName);
}

void GuitarComposerProcessor::endSessionTransaction()
{
    changeProject([](Project& project) { return project.endTransaction(); });
}

void GuitarComposerProcessor::undo()
{
    changeProject([](Project& project) { return project.undo(); });
}

void GuitarComposerProcessor::redo()
{
    changeProject([](Project& project) { return project.redo(); });
}

session::StepNames GuitarComposerProcessor::stepNames() const
{
    const juce::ScopedLock lock(stateLock_);
    return project_.stepNames();
}

session::SectionId GuitarComposerProcessor::currentSectionId() const
{
    const juce::ScopedLock lock(stateLock_);
    return project_.currentSectionId();
}

void GuitarComposerProcessor::setCurrentSection(const session::SectionId id)
{
    {
        const juce::ScopedLock lock(stateLock_);
        if (!project_.open(id))
        {
            return;
        }
    }
    publishCurrentSection();
}

void GuitarComposerProcessor::setLoopSection(const bool loop)
{
    if (loopSection_.exchange(loop) != loop)
    {
        markProjectChanged();
    }
}

void GuitarComposerProcessor::setFollowHost(const bool follow)
{
    if (followHost_.exchange(follow) != follow)
    {
        markProjectChanged();
        checkSongMeter();
    }
}

void GuitarComposerProcessor::setInternalTempo(const double bpm)
{
    if (!isInternalTempo(bpm))
    {
        return;
    }
    if (const double before = internalBpm_.exchange(bpm); !math::almostEqual(before, bpm))
    {
        markProjectChanged();
    }
}

void GuitarComposerProcessor::setInternalSignature(const theory::TimeSignature& signature)
{
    if (!theory::isValid(signature))
    {
        return;
    }
    if (const auto raw = rawOf(signature); internalSignature_.exchange(raw) != raw)
    {
        markProjectChanged();
        checkSongMeter();
    }
}

void GuitarComposerProcessor::publishCurrentSection()
{
    const auto meter = songMeter();
    const juce::ScopedLock lock(stateLock_);
    auto timeline = sectionTimeline(project_.currentSection(), meter);
    if (timeline == publishedTimeline_)
    {
        return;
    }
    sectionPlayer_.publish(timeline);
    publishedTimeline_ = std::move(timeline);
}

ScaleChordType GuitarComposerProcessor::scaleChordType() const
{
    const juce::ScopedLock lock(stateLock_);
    return scaleChordType_;
}

void GuitarComposerProcessor::setScaleChordType(const ScaleChordType chordType)
{
    changeSaved([&] { return std::exchange(scaleChordType_, chordType) != chordType; });
}

ScaleRankingSource GuitarComposerProcessor::scaleRankingSource() const
{
    const juce::ScopedLock lock(stateLock_);
    return scaleRankingSource_;
}

void GuitarComposerProcessor::setScaleRankingSections(const std::vector<session::SectionId>& sections)
{
    changeSaved(
        [&]
        {
            scaleRankingSource_.recordedChords.reset();
            return std::exchange(scaleRankingSource_.sections, sections) != sections;
        });
}

void GuitarComposerProcessor::setScaleRankingRecordedChords(std::vector<progression::Chord> chords)
{
    const juce::ScopedLock lock(stateLock_);
    scaleRankingSource_.recordedChords = std::move(chords);
}

void GuitarComposerProcessor::setPreviewSoundEnabled(const bool enabled)
{
    if (previewSound_.exchange(enabled) != enabled)
    {
        markProjectChanged();
        notifyListeners();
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
    if (const auto xml = stateXml(currentState()); xml != nullptr)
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

    if (auto restored = restoreState(*xml, embeddedTunings(), embeddedCatalogue()))
    {
        applyState(std::move(*restored));
    }
}

void GuitarComposerProcessor::startNewSession()
{
    stopSection();
    applyState(newProjectState());
    markProjectChanged();
}

PluginState GuitarComposerProcessor::currentState() const
{
    const juce::ScopedLock lock(stateLock_);
    PluginState state;
    state.playbackSettings.previewSound = previewSound_.load();
    state.instrument = instrument_;
    state.session = project_.session();
    state.session.recordedNotes = recordedNotesWithCurrentTake();
    state.currentSectionId = project_.currentSectionId();
    state.scaleChordType = scaleChordType_;
    state.scaleRankingSections = scaleRankingSource_.sections;
    state.playbackSettings.loopSection = loopSection_.load();
    state.playbackSettings.followHost = followHost_.load();
    state.playbackSettings.internalBpm = internalBpm_.load();
    state.playbackSettings.internalSignature = signatureOf(internalSignature_.load());
    return state;
}

void GuitarComposerProcessor::applyState(PluginState state)
{
    {
        const juce::ScopedLock lock(stateLock_);
        recorder_.stop();
        instrument_ = std::move(state.instrument);
        project_.reset(std::move(state.session), state.currentSectionId);
        scaleChordType_ = state.scaleChordType;
        scaleRankingSource_ = {.sections = std::move(state.scaleRankingSections), .recordedChords = std::nullopt};
        previewSound_.store(state.playbackSettings.previewSound);
        loopSection_.store(state.playbackSettings.loopSection);
        followHost_.store(state.playbackSettings.followHost);
        internalBpm_.store(state.playbackSettings.internalBpm);
        internalSignature_.store(rawOf(state.playbackSettings.internalSignature));
    }
    publishCurrentSection();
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
