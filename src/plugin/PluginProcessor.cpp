// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/PluginProcessor.h"

#include "engine/session/Recording.h"
#include "plugin/EmbeddedData.h"
#include "plugin/audio/SectionTimeline.h"
#include "plugin/state/InstrumentState.h"
#include "plugin/state/SavedProject.h"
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
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      store_({.onUpdateNeeded =
                  [this]
              {
                  updatePlayback();
                  notifyListeners();
              },
              .onSaveNeeded = [this] { markProjectChanged(); }})
{
#if GUITARCOMPOSER_LAB
    labSettings_ = makeDefaultLabSettings();
#endif
    userSettings_->addListener(*this);
    updatePlayback();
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
    playback_.startRecording();
    notifyListeners();
}

void GuitarComposerProcessor::stopRecording()
{
    store_.changeRecording([this](session::Recording& recording)
                           { session::appendTake(recording, playback_.stopRecording()); });
    notifyListeners();
}

void GuitarComposerProcessor::clearRecording()
{
    store_.changeRecording(
        [this](session::Recording& recording)
        {
            playback_.clearCurrentTake();
            recording = {};
        });
    if (isRecording())
    {
        // The host may have saved the notes of the current take.
        markProjectChanged();
    }
    notifyListeners();
}

void GuitarComposerProcessor::collectPlayedNotes()
{
    if (playback_.collectPlayedNotes())
    {
        // The user may save during a take, so the host needs to hear about the notes played after the save.
        markProjectChanged();
        notifyListeners();
    }
}

session::Recording GuitarComposerProcessor::withCurrentTake(session::Recording recording) const
{
    session::appendTake(recording, playback_.currentTake());
    return recording;
}

session::Recording GuitarComposerProcessor::recordingWithCurrentTake() const
{
    return store_.read([this](const ProjectState& project) { return withCurrentTake(project.recording); });
}

void GuitarComposerProcessor::applySongMeterChange()
{
    if (const auto signature = playback_.timeSignature(); signature != reportedSignature_)
    {
        reportedSignature_ = signature;
        updatePlayback();
        notifyListeners();
    }
}

#if GUITARCOMPOSER_LAB
void GuitarComposerProcessor::readLabSettings(const std::function<void(const juce::ValueTree&)>& read) const
{
    read(labSettings_);
}

void GuitarComposerProcessor::updateLabSettings(const std::function<void(juce::ValueTree&)>& change)
{
    change(labSettings_);
}
#endif

guitar::Profile GuitarComposerProcessor::profileWith(const HandSettings& hand) const
{
    return store_.read([&hand](const ProjectState& project) { return profileFrom(project.settings.instrument, hand); });
}

void GuitarComposerProcessor::setTuning(const guitar::Tuning& tuning)
{
    changeInstrument([&tuning](const SongInstrument& instrument) { return instrument.withTuning(tuning); });
}

void GuitarComposerProcessor::setCapo(const std::int32_t capo)
{
    changeInstrument([capo](const SongInstrument& instrument) { return instrument.withCapo(capo); });
}

void GuitarComposerProcessor::changeInstrument(const std::function<SongInstrument(const SongInstrument&)>& change)
{
    store_.endPendingEdit(session::PendingEditKind::CancelledAtEnd);
    store_.changeSettings([&change](ProjectSettings& settings) { settings.instrument = change(settings.instrument); });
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
    return store_.read([](const ProjectState& project) { return project.history.shared(); });
}

std::shared_ptr<const session::Session> GuitarComposerProcessor::committedSession() const
{
    return store_.read([](const ProjectState& project) { return project.history.committedSession(); });
}

void GuitarComposerProcessor::undo()
{
    store_.undo();
}

void GuitarComposerProcessor::redo()
{
    store_.redo();
}

session::StepNames GuitarComposerProcessor::stepNames() const
{
    return store_.read([](const ProjectState& project) { return project.history.stepNames(); });
}

session::SectionId GuitarComposerProcessor::currentSectionId() const
{
    return store_.read([](const ProjectState& project) { return project.currentSectionId; });
}

void GuitarComposerProcessor::setCurrentSection(const session::SectionId id)
{
    store_.openSection(id);
}

PlaybackSettings GuitarComposerProcessor::playbackSettings() const
{
    return store_.read([](const ProjectState& project) { return project.settings.playbackSettings; });
}

void GuitarComposerProcessor::setPreviewSoundEnabled(const bool enabled)
{
    store_.changeSettings([enabled](ProjectSettings& settings) { settings.playbackSettings.previewSound = enabled; });
}

void GuitarComposerProcessor::setLoopSection(const bool loop)
{
    store_.changeSettings([loop](ProjectSettings& settings) { settings.playbackSettings.loopSection = loop; });
}

void GuitarComposerProcessor::setFollowHost(const bool follow)
{
    store_.changeSettings([follow](ProjectSettings& settings) { settings.playbackSettings.followHost = follow; });
}

void GuitarComposerProcessor::setInternalTempo(const double bpm)
{
    store_.changeSettings([bpm](ProjectSettings& settings) { settings.playbackSettings.internalBpm = bpm; });
}

void GuitarComposerProcessor::setInternalSignature(const theory::TimeSignature& signature)
{
    store_.changeSettings([&signature](ProjectSettings& settings)
                          { settings.playbackSettings.internalSignature = signature; });
}

void GuitarComposerProcessor::updatePlayback()
{
    store_.read(
        [this](const ProjectState& project)
        {
            playback_.setSettings(project.settings.playbackSettings);
            playback_.publishSection(sectionTimeline(currentSectionIn(project), songMeter()));
        });
}

ScaleChordType GuitarComposerProcessor::scaleChordType() const
{
    return store_.read([](const ProjectState& project) { return project.settings.scaleChordType; });
}

void GuitarComposerProcessor::setScaleChordType(const ScaleChordType chordType)
{
    store_.changeSettings([chordType](ProjectSettings& settings) { settings.scaleChordType = chordType; });
}

ScaleRankingSource GuitarComposerProcessor::scaleRankingSource() const
{
    return store_.read(
        [](const ProjectState& project)
        {
            return ScaleRankingSource{.sections = project.settings.scaleRankingSections,
                                      .recordedChords = project.scaleRankingRecordedChords};
        });
}

void GuitarComposerProcessor::setScaleRankingSections(const std::vector<session::SectionId>& sections)
{
    store_.setScaleRankingSections(sections);
}

void GuitarComposerProcessor::setScaleRankingRecordedChords(std::vector<progression::Chord> chords)
{
    store_.setScaleRankingRecordedChords(std::move(chords));
}

void GuitarComposerProcessor::markProjectChanged()
{
    updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
}

void GuitarComposerProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    const auto saved = store_.read(
        [this](const ProjectState& project)
        {
            auto toSave = projectToSave(project);
            toSave.recording = withCurrentTake(std::move(toSave.recording));
            return toSave;
        });
    if (const auto xml = projectXml(saved); xml != nullptr)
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

    if (auto restored = restoreProject(*xml, embeddedTunings(), embeddedCatalogue()))
    {
        playback_.stopRecording();
        store_.load(std::move(*restored));
    }
}

void GuitarComposerProcessor::startNewSession()
{
    playback_.stopSection();
    playback_.stopRecording();
    store_.startNewSession();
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
