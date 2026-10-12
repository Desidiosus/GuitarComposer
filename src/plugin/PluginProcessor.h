// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Profile.h"
#include "engine/guitar/ShapeLibrary.h"
#include "engine/guitar/TuningCatalogue.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/Constants.h"
#include "plugin/AuditionPlayer.h"
#include "plugin/InstrumentState.h"
#include "plugin/MidiClip.h"
#include "plugin/PreviewSynth.h"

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
                                      public juce::ChangeBroadcaster
{
  public:
    GuitarComposerProcessor();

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

    void readState(const std::function<void(const juce::ValueTree&)>& read) const;
    void updateState(const std::function<void(juce::ValueTree&)>& change);

    juce::String formatName() const;
    bool previewSoundEnabled() const { return previewSound_.load(); }
    void setPreviewSoundEnabled(bool enabled);

    static const theory::LoadedCatalogue& catalogue();
    static const guitar::TuningCatalogue* tunings();
    static const guitar::ShapeLibrary* shapeLibrary();
    static const theory::LoadError* guitarDataError();
    theory::DisplayOptions displayOptions() const;
    void setDisplayOptions(const theory::DisplayOptions& options);

    // Every tab voices chords with the profile and known shapes, so changing either notifies the change
    // listeners at once. Call these on the message thread.
    guitar::Profile profile() const;
    void setProfile(const guitar::Profile& profile);
    GuitarSetup guitarSetup() const;
    void setShapeKnown(const guitar::ShapeKey& key, bool known);
    // Only mirrors the chord diagrams, so it does not notify the change listeners.
    bool leftHanded() const;
    void setLeftHanded(bool leftHanded);

  protected:
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

  private:
    static constexpr int kNotesPerHeldWord = 64;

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

    mutable juce::CriticalSection stateLock_;
    juce::ValueTree state_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GuitarComposerProcessor)
};

} // namespace guitarcomposer::plugin
