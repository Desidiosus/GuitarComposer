// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/shapes/ShapeGenerator.h"
#include "plugin/audio/Playback.h"
#include "plugin/settings/SharedUserSettings.h"
#include "plugin/state/ProjectStore.h"

#include <atomic>
#include <clap-juce-extensions/clap-juce-extensions.h>
#include <cstdint>
#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>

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

    ProjectStore& store() { return store_; }
    /// Change settings through ProjectStore and recordings through GuitarComposerProcessor, so the project saves them.
    Playback& playback() { return playback_; }
    std::uint32_t processCallCount() const { return processCalls_.load(); }
    theory::Meter songMeter() const { return {.changes = {playback_.timeSignature()}}; }

    void startRecording();
    void stopRecording();
    void clearRecording();
    bool isRecording() const { return playback_.isRecording(); }
    session::Recording recordingWithCurrentTake() const;

#if GUITARCOMPOSER_LAB
    void readLabSettings(const std::function<void(const juce::ValueTree&)>& read) const;
    void updateLabSettings(const std::function<void(juce::ValueTree&)>& change);
#endif

    juce::String formatName() const;

    /// Resets the whole project and clears the undo history.
    void startNewSession();

    SharedUserSettings& userSettings() const { return *userSettings_; }
    theory::DisplayOptions displayOptions() const;
    guitar::VoicingSetup guitarSetup() const;
    void userSettingsChanged() override;
    /// Listeners are up to date when this returns, unless it is called outside the message thread.
    void notifyListeners();

  protected:
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

  private:
    [[nodiscard]] session::Recording withCurrentTake(session::Recording recording) const;
    void markProjectChanged();
    void collectPlayedNotes();
    void applySongMeterChange();
    void updatePlayback();
    juce::AudioProcessorEditor* createEditor() override;

    Playback playback_;
    std::atomic<std::uint32_t> processCalls_{0};
    theory::TimeSignature reportedSignature_{};

    juce::SharedResourcePointer<SharedUserSettings> userSettings_;
    ProjectStore store_;
#if GUITARCOMPOSER_LAB
    juce::ValueTree labSettings_;
#endif

    // Runs whether or not the editor is open, because the host's meter changes what plays.
    juce::TimedCallback housekeepingTimer_{[this]
                                           {
                                               playback_.collectGarbage();
                                               collectPlayedNotes();
                                               applySongMeterChange();
                                           }};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GuitarComposerProcessor)
};

} // namespace guitarcomposer::plugin
