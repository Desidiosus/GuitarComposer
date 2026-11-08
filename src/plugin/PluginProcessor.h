// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/guitar/shapes/ShapeGenerator.h"
#include "engine/sketch/History.h"
#include "engine/theory/Constants.h"
#include "plugin/audio/AuditionPlayer.h"
#include "plugin/audio/PreviewSynth.h"
#include "plugin/midi/MidiClip.h"
#include "plugin/settings/SharedUserSettings.h"

#include <array>
#include <atomic>
#include <clap-juce-extensions/clap-juce-extensions.h>
#include <cstdint>
#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>
#include <string_view>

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

    void audition(const MidiClip& clip);
    void stopAudition();
    void panic();
    void collectGarbage();

    std::uint32_t processCallCount() const { return processCalls_.load(); }
    double hostBpm() const { return currentBpm_.load(); }
    std::array<bool, theory::kMidiNoteCount> heldInputNotes() const;

#if GUITARCOMPOSER_LAB
    void readLabSettings(const std::function<void(const juce::ValueTree&)>& read) const;
    void updateLabSettings(const std::function<void(juce::ValueTree&)>& change);
#endif

    juce::String formatName() const;
    bool previewSoundEnabled() const { return previewSound_.load(); }
    void setPreviewSoundEnabled(bool enabled);

    sketch::Sketch sketch() const;
    void editSketch(std::string_view stepName, const std::function<void(sketch::Sketch&)>& change);
    void beginSketchGesture(std::string_view stepName);
    void endSketchGesture();
    void undo();
    void redo();
    sketch::StepNames stepNames() const;

    SharedUserSettings& userSettings() const { return *userSettings_; }
    theory::DisplayOptions displayOptions() const;
    void setTuning(const guitar::Tuning& tuning);
    void setCapo(std::int32_t capo);
    guitar::Setup guitarSetup() const;
    guitar::Profile guitarProfile() const;
    guitar::Profile profileWith(const HandSettings& hand) const;
    void userSettingsChanged() override;

  protected:
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

  private:
    static constexpr std::int32_t kNotesPerHeldWord = 64;

    void updateState(const std::function<void(juce::ValueTree&)>& change);
    void changeHistory(const std::function<bool(sketch::History&)>& change);
    void updateInstrument(const std::function<void(juce::ValueTree&)>& change);
    void updateTempoFromHost();
    void trackInputNotes(const juce::MidiBuffer& midi);
    void renderPreview(juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi);
    void releaseHeldNotes();
    void emitPanic(juce::MidiBuffer& output);
    juce::AudioProcessorEditor* createEditor() override;

    AuditionPlayer player_;
    PreviewSynth synth_;
    juce::MidiBuffer generated_;
    juce::MidiBuffer synthInput_;

    std::atomic<std::uint32_t> processCalls_{0};
    std::atomic<double> currentBpm_{0.0};
    std::atomic<bool> panicRequested_{false};
    std::atomic<bool> previewSound_{true};
    bool previewWasOn_ = true;
    std::array<std::atomic<std::uint64_t>, theory::kMidiNoteCount / kNotesPerHeldWord> heldNotes_{};

    juce::SharedResourcePointer<SharedUserSettings> userSettings_;
    mutable juce::CriticalSection stateLock_;
    juce::ValueTree state_;
    sketch::History history_;
#if GUITARCOMPOSER_LAB
    juce::ValueTree labSettings_;
#endif

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GuitarComposerProcessor)
};

} // namespace guitarcomposer::plugin
