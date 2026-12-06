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
#include "plugin/midi/HeldNotes.h"
#include "plugin/midi/MidiClip.h"
#include "plugin/settings/SharedUserSettings.h"
#include "plugin/sketch/ProjectSession.h"
#include "plugin/sketch/ScaleColour.h"
#include "plugin/state/InstrumentState.h"
#include "plugin/state/PluginState.h"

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
    bool auditionPlaying(AuditionId id) const { return player_.playing(id); }
    void panic();

    std::uint32_t processCallCount() const { return processCalls_.load(); }
    double playbackTempo() const;
    analysis::TimeSignature songSignature() const;
    analysis::Meter songMeter() const { return {.changes = {songSignature()}}; }
    std::array<bool, theory::kMidiNoteCount> heldInputNotes() const { return heldNotes_.snapshot(); }

#if GUITARCOMPOSER_LAB
    void readLabSettings(const std::function<void(const juce::ValueTree&)>& read) const;
    void updateLabSettings(const std::function<void(juce::ValueTree&)>& change);
#endif

    juce::String formatName() const;
    bool previewSoundEnabled() const { return previewSound_.load(); }
    void setPreviewSoundEnabled(bool enabled);

    /// Saved with the project, so the open tab survives closing the window. Switching tabs is not an undo step.
    sketch::SectionId openSection() const;
    void setOpenSection(sketch::SectionId id);
    /// Saved with the project. Switching colours is not an undo step.
    ScaleColour scaleColour() const;
    void setScaleColour(ScaleColour colour);
    /// Empty means every section. The list can name deleted sections.
    /// Saved with the project. Changing it is not an undo step.
    std::vector<sketch::SectionId> scaleRanking() const;
    void setScaleRanking(const std::vector<sketch::SectionId>& sections);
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
    void setInternalSignature(const analysis::TimeSignature& signature);
    std::shared_ptr<const sketch::Sketch> sketch() const;
    /// Returns the result of \p change, or a default value when a project load cancelled the gesture first.
    template <typename Change> auto editSketch(std::string_view stepName, Change&& change);
    void beginSketchGesture(std::string_view stepName);
    void endSketchGesture();
    void undo();
    void redo();
    sketch::StepNames stepNames() const;
    /// Resets the whole project and clears the undo history.
    void startNewSketch();

    SharedUserSettings& userSettings() const { return *userSettings_; }
    theory::DisplayOptions displayOptions() const;
    void setTuning(const guitar::Tuning& tuning);
    void setCapo(std::int32_t capo);
    guitar::Setup guitarSetup() const;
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
    void editSketchWith(std::string_view stepName, const std::function<void(sketch::Sketch&)>& change);
    void changeSession(const std::function<bool(ProjectSession&)>& change);
    void collectGarbage();
    void checkSongMeter();
    HostTransport readHostPosition();
    HostTransport readDawPosition();
    [[nodiscard]] double dawTempo() const;
    void publishOpenSection();
    void renderPreview(juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi);
    juce::AudioProcessorEditor* createEditor() override;

    AuditionPlayer player_;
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
    analysis::TimeSignature reportedSignature_{};
    bool previewWasOn_{};
    HeldNotes heldNotes_;

    juce::SharedResourcePointer<SharedUserSettings> userSettings_;
    mutable juce::CriticalSection stateLock_;
    SongInstrument instrument_;
    ProjectSession session_;
    ScaleColour scaleColour_{};
    std::vector<sketch::SectionId> scaleRanking_;
    std::optional<SectionTimeline> publishedTimeline_;
#if GUITARCOMPOSER_LAB
    juce::ValueTree labSettings_;
#endif

    // Runs whether or not the editor is open, because the host's meter changes what plays.
    juce::TimedCallback upkeep_{[this]
                                {
                                    collectGarbage();
                                    checkSongMeter();
                                }};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GuitarComposerProcessor)
};

template <typename Change> auto GuitarComposerProcessor::editSketch(const std::string_view stepName, Change&& change)
{
    using Result = std::invoke_result_t<Change&, sketch::Sketch&>;
    if constexpr (std::is_void_v<Result>)
    {
        editSketchWith(stepName, change);
    }
    else
    {
        Result result{};
        editSketchWith(stepName, [&change, &result](sketch::Sketch& sketch) { result = change(sketch); });
        return result;
    }
}

} // namespace guitarcomposer::plugin
