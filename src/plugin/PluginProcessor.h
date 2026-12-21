// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/guitar/shapes/ShapeGenerator.h"
#include "engine/theory/Constants.h"
#include "plugin/audio/AuditionPlayer.h"
#include "plugin/audio/HostMeter.h"
#include "plugin/audio/NoteMerge.h"
#include "plugin/audio/PreviewSynth.h"
#include "plugin/audio/SectionPlayer.h"
#include "plugin/audio/SectionTimeline.h"
#include "plugin/audio/SectionTransport.h"
#include "plugin/audio/Tempo.h"
#include "plugin/chords/ScaleChordType.h"
#include "plugin/chords/ScaleRanking.h"
#include "plugin/midi/HeldNotes.h"
#include "plugin/midi/MidiClip.h"
#include "plugin/midi/MidiRecorder.h"
#include "plugin/settings/SharedUserSettings.h"
#include "plugin/state/InstrumentState.h"
#include "plugin/state/PluginState.h"
#include "plugin/state/Project.h"

#include <array>
#include <atomic>
#include <clap-juce-extensions/clap-juce-extensions.h>
#include <cstdint>
#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include <optional>
#include <string_view>
#include <type_traits>
#include <vector>

namespace guitarcomposer::plugin
{

class GuitarComposerProcessor final : public juce::AudioProcessor,
                                      public clap_juce_extensions::clap_properties,
                                      public juce::ChangeBroadcaster,
                                      SharedUserSettings::Listener
{
  public:
    GuitarComposerProcessor();
    ~GuitarComposerProcessor() override;

    void prepareToPlay(double sampleRate, std::int32_t samplesPerBlock) override;
    void releaseResources() override {}
    using AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;

    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    std::int32_t getNumPrograms() override { return 1; }
    std::int32_t getCurrentProgram() override { return 0; }
    void setCurrentProgram(std::int32_t) override {}
    const juce::String getProgramName(std::int32_t) override { return {}; }
    void changeProgramName(std::int32_t, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destination) override;
    void setStateInformation(const void* data, std::int32_t size) override;

    AuditionId audition(const MidiClip& clip);
    void stopAudition();
    bool auditionPlaying(AuditionId id) const { return auditionPlayer_.playing(id); }
    void panic();

    std::uint32_t processCallCount() const { return processCalls_.load(); }
    double playbackTempo() const;
    theory::TimeSignature songSignature() const;
    theory::Meter songMeter() const { return {.changes = {songSignature()}}; }
    std::array<bool, theory::kMidiNoteCount> heldInputNotes() const { return heldNotes_.snapshot(); }

    void startRecording();
    /// Adds the current take to the recording as one undo step.
    void stopRecording();
    bool isRecording() const { return recorder_.isRecording(); }
    std::vector<analysis::NoteEvent> recordedNotesWithCurrentTake() const;

#if GUITARCOMPOSER_LAB
    void readLabSettings(const std::function<void(const juce::ValueTree&)>& read) const;
    void updateLabSettings(const std::function<void(juce::ValueTree&)>& change);
#endif

    juce::String formatName() const;
    bool previewSoundEnabled() const { return previewSound_.load(); }
    void setPreviewSoundEnabled(bool enabled);

    /// Saved with the project, so the current section survives closing the window. Switching tabs is not an undo step.
    session::SectionId currentSectionId() const;
    void setCurrentSection(session::SectionId id);
    /// Saved with the project. Switching chord types is not an undo step.
    ScaleChordType scaleChordType() const;
    void setScaleChordType(ScaleChordType chordType);
    /// ScaleRankingSource::sections can name deleted sections.
    /// The sections are saved with the project. The recorded chords aren't. Changing the ranking is not an undo step.
    ScaleRankingSource scaleRankingSource() const;
    void setScaleRankingSections(const std::vector<session::SectionId>& sections);
    void setScaleRankingRecordedChords(std::vector<progression::Chord> chords);
    void playSection() { sectionPlayer_.requestPlay(); }
    void stopSection() { sectionPlayer_.requestStop(); }
    bool sectionPlaying() const { return sectionPlayer_.playing(); }
    std::optional<double> sectionPlayingBeat() const { return sectionPlayer_.playingBeat(); }
    /// Saved with the project. Switching the loop is not an undo step.
    bool loopSection() const { return loopSection_.load(); }
    void setLoopSection(bool loop);
    /// Saved with the project. Switching Follow host is not an undo step.
    bool followHost() const { return followHost_.load(); }
    void setFollowHost(bool follow);
    void setInternalTempo(double bpm);
    void setInternalSignature(const theory::TimeSignature& signature);
    std::shared_ptr<const session::Session> session() const;
    /// Returns the result of \p change, or a default value when a project load cancelled the transaction first.
    template <typename Change> auto editSession(std::string_view stepName, Change&& change);
    void beginSessionTransaction(std::string_view stepName);
    void endSessionTransaction();
    void undo();
    void redo();
    session::StepNames stepNames() const;
    /// Resets the whole project and clears the undo history.
    void startNewSession();

    SharedUserSettings& userSettings() const { return *userSettings_; }
    theory::DisplayOptions displayOptions() const;
    void setTuning(const guitar::Tuning& tuning);
    void setCapo(std::int32_t capo);
    guitar::VoicingSetup guitarSetup() const;
    guitar::Profile profileWith(const HandSettings& hand) const;
    void userSettingsChanged() override;
    /// A listener that refreshed at this count can skip a queued change message.
    std::uint64_t changeCount() const { return changes_.load(); }
    void notifyListenersNow();

  protected:
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

  private:
    [[nodiscard]] PluginState currentState() const;
    void applyState(PluginState state);
    void setInstrument(const std::function<SongInstrument(const SongInstrument&)>& change);
    /// Runs \p change under the state lock. When it returns true, the host hears the project changed.
    void changeSaved(const std::function<bool()>& change);
    void markProjectChanged();
    /// Every change message must go through this or notifyListenersNow(), or changeCount() misses it.
    void notifyListeners();
    void editSessionWith(std::string_view stepName, const std::function<void(session::Session&)>& change);
    void changeProject(const std::function<bool(Project&)>& change);
    void collectGarbage();
    void collectPlayedNotes();
    void checkSongMeter();
    HostTransport readHostPosition();
    HostTransport readDawPosition();
    [[nodiscard]] double dawTempo() const;
    void publishCurrentSection();
    void renderPreview(juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi);
    juce::AudioProcessorEditor* createEditor() override;

    AuditionPlayer auditionPlayer_;
    SectionPlayer sectionPlayer_;
    NoteMerge noteMerge_;
    juce::MidiBuffer inputMidi_;
    juce::MidiBuffer sectionMidi_;
    juce::MidiBuffer auditionMidi_;
    PreviewSynth synth_;

    std::atomic<std::uint32_t> processCalls_{0};
    std::atomic<double> currentBpm_{0.0};
    std::atomic<RawSignature> hostSignature_{};
    static_assert(std::atomic<RawSignature>::is_always_lock_free);
    std::atomic<bool> panicRequested_{false};
    std::atomic<bool> previewSound_;
    std::atomic<bool> loopSection_;
    std::atomic<bool> followHost_;
    std::atomic<double> internalBpm_;
    std::atomic<RawSignature> internalSignature_;
    std::atomic<std::uint64_t> changes_{0};
    theory::TimeSignature reportedSignature_{};
    bool previewWasOn_{};
    HeldNotes heldNotes_;
    MidiRecorder recorder_;

    juce::SharedResourcePointer<SharedUserSettings> userSettings_;
    mutable juce::CriticalSection stateLock_;
    SongInstrument instrument_;
    Project project_;
    ScaleChordType scaleChordType_{};
    ScaleRankingSource scaleRankingSource_;
    std::optional<SectionTimeline> publishedTimeline_;
#if GUITARCOMPOSER_LAB
    juce::ValueTree labSettings_;
#endif

    // Runs whether or not the editor is open, because the host's meter changes what plays.
    juce::TimedCallback housekeepingTimer_{[this]
                                           {
                                               collectGarbage();
                                               collectPlayedNotes();
                                               checkSongMeter();
                                           }};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GuitarComposerProcessor)
};

template <typename Change> auto GuitarComposerProcessor::editSession(const std::string_view stepName, Change&& change)
{
    using Result = std::invoke_result_t<Change&, session::Session&>;
    if constexpr (std::is_void_v<Result>)
    {
        editSessionWith(stepName, change);
    }
    else
    {
        Result result{};
        editSessionWith(stepName, [&change, &result](session::Session& session) { result = change(session); });
        return result;
    }
}

} // namespace guitarcomposer::plugin
