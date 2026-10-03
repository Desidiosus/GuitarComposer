// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/PreviewSynth.h"

#include <cmath>

namespace guitarcomposer::plugin
{
namespace
{

constexpr int kVoiceCount = 16;

struct AnySound final : juce::SynthesiserSound
{
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
};

class SineVoice final : public juce::SynthesiserVoice
{
  public:
    using SynthesiserVoice::renderNextBlock;

    bool canPlaySound(juce::SynthesiserSound*) override { return true; }

    void startNote(const int note, const float velocity, juce::SynthesiserSound*, int) override
    {
        const double increment = juce::MathConstants<double>::twoPi *
                                 juce::MidiMessage::getMidiNoteInHertz(note) / getSampleRate();
        stepCos_ = std::cos(increment);
        stepSin_ = std::sin(increment);
        phaseCos_ = 1.0;
        phaseSin_ = 0.0;
        level_ = velocity * kFullVelocityLevel;
        releasing_ = false;
    }

    void stopNote(float, const bool allowTailOff) override
    {
        if (allowTailOff)
        {
            releasing_ = true;
        }
        else
        {
            reset();
        }
    }

    void pitchWheelMoved(int) override {}
    void controllerMoved(int, int) override {}

    void renderNextBlock(juce::AudioBuffer<float>& output, int start, int count) override
    {
        if (!isVoiceActive())
        {
            return;
        }

        auto* const* channels = output.getArrayOfWritePointers();
        const int numChannels = output.getNumChannels();
        for (; count > 0; --count)
        {
            addSample(channels, numChannels, start++);
            advancePhase();
            if (releasing_)
            {
                fade();
                if (isSilent())
                {
                    reset();
                    break;
                }
            }
        }
        normalisePhase();
    }

  private:
    void addSample(float* const* channels, const int numChannels, const int index) const
    {
        const auto sample = static_cast<float>(phaseSin_ * level_);
        for (int channel = 0; channel < numChannels; ++channel)
        {
            channels[channel][index] += sample;
        }
    }

    void advancePhase()
    {
        const double nextCos = phaseCos_ * stepCos_ - phaseSin_ * stepSin_;
        phaseSin_ = phaseSin_ * stepCos_ + phaseCos_ * stepSin_;
        phaseCos_ = nextCos;
    }

    void fade() { level_ *= 0.9995; }

    [[nodiscard]] bool isSilent() const { return level_ < 0.0005; }

    void normalisePhase()
    {
        const double length = std::sqrt(phaseCos_ * phaseCos_ + phaseSin_ * phaseSin_);
        phaseCos_ /= length;
        phaseSin_ /= length;
    }

    void reset()
    {
        clearCurrentNote();
        releasing_ = false;
    }

    double phaseCos_ = 1.0;
    double phaseSin_ = 0.0;
    double stepCos_ = 1.0;
    double stepSin_ = 0.0;
    double level_ = 0.0;
    bool releasing_ = false;
};

} // namespace

PreviewSynth::PreviewSynth()
{
    for (int voice = 0; voice < kVoiceCount; ++voice)
    {
        synth_.addVoice(new SineVoice());
    }
    synth_.addSound(new AnySound());
}

// juce::Synthesiser locks internally. Every call here runs on the audio thread or in prepareToPlay,
// so that lock is never contended and the audio thread does not block on it.
void PreviewSynth::prepare(const double sampleRate)
{
    synth_.setCurrentPlaybackSampleRate(sampleRate);
}

void PreviewSynth::render(juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi)
{
    synth_.renderNextBlock(buffer, midi, 0, buffer.getNumSamples());
}

void PreviewSynth::allNotesOff()
{
    synth_.allNotesOff(0, false);
}

} // namespace guitarcomposer::plugin
