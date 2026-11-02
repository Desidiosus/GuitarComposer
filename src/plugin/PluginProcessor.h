// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Profile.h"
#include "engine/guitar/ShapeGenerator.h"
#include "engine/theory/Constants.h"
#include "plugin/AuditionPlayer.h"
#include "plugin/MidiClip.h"
#include "plugin/PreviewSynth.h"
#include "plugin/SharedUserSettings.h"

#include <array>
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

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    using AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;

    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destination) override;
    void setStateInformation(const void* data, int size) override;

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

    SharedUserSettings& userSettings() const { return *userSettings_; }
    theory::DisplayOptions displayOptions() const;
    ChordNameSettings chordNames() const;
    void setChordNames(const ChordNameSettings& before, const ChordNameSettings& after) const;
    void setTuning(const guitar::Tuning& tuning);
    void setCapo(int capo);
    void setHand(const HandSettings& before, const HandSettings& after) const;
    guitar::Setup guitarSetup() const;
    void setShapeKnown(const guitar::ShapeKey& key, bool known) const;
    bool leftHanded() const;
    void setLeftHanded(bool leftHanded) const;
    void userSettingsChanged() override;

  protected:
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

  private:
    static constexpr int kNotesPerHeldWord = 64;

    guitar::Profile profileWith(const HandSettings& hand) const;
    void updateState(const std::function<void(juce::ValueTree&)>& change);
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
#if GUITARCOMPOSER_LAB
    juce::ValueTree labSettings_;
#endif

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GuitarComposerProcessor)
};

} // namespace guitarcomposer::plugin
