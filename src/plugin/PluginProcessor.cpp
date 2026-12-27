// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/PluginProcessor.h"

#include "engine/session/Recording.h"
#include "plugin/EmbeddedData.h"
#include "plugin/audio/SectionTimeline.h"
#include "plugin/audio/TransportText.h"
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
    playback_.prepare(sampleRate);
}

bool GuitarComposerProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return output == juce::AudioChannelSet::stereo() || output == juce::AudioChannelSet::mono();
}

void GuitarComposerProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    processCalls_.fetch_add(1, std::memory_order_relaxed);
    playback_.processBlock(buffer, midi, getPlayHead());
}

void GuitarComposerProcessor::startRecording()
{
    {
        const juce::ScopedLock lock(stateLock_);
        playback_.startRecording();
    }
    notifyListeners();
}

void GuitarComposerProcessor::stopRecording()
{
    changeSavedState(
        [this]
        {
            const auto take = playback_.stopRecording();
            session::appendTake(recordedNotes_, take, songMeter());
            return !take.empty();
        });
    notifyListeners();
}

void GuitarComposerProcessor::clearRecording()
{
    changeSavedState(
        [this]
        {
            playback_.clearCurrentTake();
            recordedNotes_.clear();
            return true;
        });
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
        changed = playback_.collectPlayedNotes();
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
    auto notes = recordedNotes_;
    session::appendTake(notes, playback_.currentTake(), songMeter());
    return notes;
}

void GuitarComposerProcessor::applySongMeterChange()
{
    if (const auto signature = playback_.timeSignature(); signature != reportedSignature_)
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
    cancelPendingSessionEdit();
    changeSavedState(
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
    bool committedChanged = false;
    {
        const juce::ScopedLock lock(stateLock_);
        const auto committedBefore = project_.committedSession();
        changed = change(project_);
        const auto committedAfter = project_.committedSession();
        committedChanged = committedAfter != committedBefore && *committedAfter != *committedBefore;
    }
    // Drags and pending edits can change the session many times, so the host only hears about the result.
    if (committedChanged)
    {
        markProjectChanged();
    }
    if (changed)
    {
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
    cancelPendingSessionEdit();
    const juce::ScopedLock lock(stateLock_);
    project_.beginTransaction(stepName);
}

void GuitarComposerProcessor::endSessionTransaction()
{
    changeProject([](Project& project) { return project.endTransaction(); });
}

void GuitarComposerProcessor::applyPendingSessionEdit(const std::string_view stepName,
                                                      const std::function<void(session::Session&)>& change)
{
    changeProject([stepName, &change](Project& project) { return project.applyPendingEdit(stepName, change); });
}

void GuitarComposerProcessor::keepPendingSessionEdit()
{
    changeProject([](Project& project) { return project.keepPendingEdit(); });
}

void GuitarComposerProcessor::cancelPendingSessionEdit()
{
    changeProject([](Project& project) { return project.cancelPendingEdit(); });
}

bool GuitarComposerProcessor::hasPendingSessionEdit() const
{
    const juce::ScopedLock lock(stateLock_);
    return project_.hasPendingEdit();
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
    changeProject([id](Project& project) { return project.open(id); });
}

PlaybackSettings GuitarComposerProcessor::playbackSettings() const
{
    const juce::ScopedLock lock(stateLock_);
    return playbackSettings_;
}

void GuitarComposerProcessor::changePlaybackSettings(const std::function<void(PlaybackSettings&)>& change)
{
    changeSavedState(
        [&]
        {
            const auto previousSettings = playbackSettings_;
            change(playbackSettings_);
            playback_.setSettings(playbackSettings_);
            return playbackSettings_ != previousSettings;
        });
    applySongMeterChange();
}

void GuitarComposerProcessor::setPreviewSoundEnabled(const bool enabled)
{
    changePlaybackSettings([enabled](PlaybackSettings& settings) { settings.previewSound = enabled; });
    notifyListeners();
}

void GuitarComposerProcessor::setLoopSection(const bool loop)
{
    changePlaybackSettings([loop](PlaybackSettings& settings) { settings.loopSection = loop; });
}

void GuitarComposerProcessor::setFollowHost(const bool follow)
{
    changePlaybackSettings([follow](PlaybackSettings& settings) { settings.followHost = follow; });
}

void GuitarComposerProcessor::setInternalTempo(const double bpm)
{
    if (isInternalTempo(bpm))
    {
        changePlaybackSettings([bpm](PlaybackSettings& settings) { settings.internalBpm = bpm; });
    }
}

void GuitarComposerProcessor::setInternalSignature(const theory::TimeSignature& signature)
{
    if (theory::isValid(signature))
    {
        changePlaybackSettings([&signature](PlaybackSettings& settings) { settings.internalSignature = signature; });
    }
}

void GuitarComposerProcessor::publishCurrentSection()
{
    const auto meter = songMeter();
    const juce::ScopedLock lock(stateLock_);
    playback_.publishSection(sectionTimeline(project_.currentSection(), meter));
}

ScaleChordType GuitarComposerProcessor::scaleChordType() const
{
    const juce::ScopedLock lock(stateLock_);
    return scaleChordType_;
}

void GuitarComposerProcessor::setScaleChordType(const ScaleChordType chordType)
{
    changeSavedState([&] { return std::exchange(scaleChordType_, chordType) != chordType; });
}

ScaleRankingSource GuitarComposerProcessor::scaleRankingSource() const
{
    const juce::ScopedLock lock(stateLock_);
    return scaleRankingSource_;
}

void GuitarComposerProcessor::setScaleRankingSections(const std::vector<session::SectionId>& sections)
{
    changeSavedState(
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

void GuitarComposerProcessor::changeSavedState(const std::function<bool()>& change)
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
    playback_.stopSection();
    applyState(newProjectState());
    markProjectChanged();
}

PluginState GuitarComposerProcessor::currentState() const
{
    const juce::ScopedLock lock(stateLock_);
    PluginState state;
    state.instrument = instrument_;
    state.session = project_.sessionWithoutPendingEdit();
    state.recordedNotes = recordedNotesWithCurrentTake();
    state.currentSectionId = project_.currentSectionId();
    state.scaleChordType = scaleChordType_;
    state.scaleRankingSections = scaleRankingSource_.sections;
    state.playbackSettings = playbackSettings_;
    return state;
}

void GuitarComposerProcessor::applyState(PluginState state)
{
    {
        const juce::ScopedLock lock(stateLock_);
        playback_.stopRecording();
        instrument_ = std::move(state.instrument);
        project_.reset(std::move(state.session), state.currentSectionId);
        recordedNotes_ = std::move(state.recordedNotes);
        scaleChordType_ = state.scaleChordType;
        scaleRankingSource_ = {.sections = std::move(state.scaleRankingSections), .recordedChords = std::nullopt};
        playbackSettings_ = state.playbackSettings;
        playback_.setSettings(playbackSettings_);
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
