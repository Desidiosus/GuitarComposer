// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/PreviewSynth.h"

#include <cmath>
#include <cstdint>

namespace guitarcomposer::plugin
{
namespace
{

constexpr std::int32_t kVoiceCount = 16;

struct AnySound final : juce::SynthesiserSound
{
    bool appliesToNote(std::int32_t) override { return true; }
    bool appliesToChannel(std::int32_t) override { return true; }
};

class SineVoice final : public juce::SynthesiserVoice
{
  public:
    using SynthesiserVoice::renderNextBlock;

    bool canPlaySound(juce::SynthesiserSound*) override { return true; }

    void startNote(const std::int32_t note, const float velocity, juce::SynthesiserSound*, std::int32_t) override
    {
        const double increment =
            juce::MathConstants<double>::twoPi * juce::MidiMessage::getMidiNoteInHertz(note) / getSampleRate();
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

    void pitchWheelMoved(std::int32_t) override {}
    void controllerMoved(std::int32_t, std::int32_t) override {}

    void renderNextBlock(juce::AudioBuffer<float>& output, std::int32_t start, std::int32_t count) override
    {
        if (!isVoiceActive())
        {
            return;
        }

        auto* const* channels = output.getArrayOfWritePointers();
        const std::int32_t numChannels = output.getNumChannels();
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
    void addSample(float* const* channels, const std::int32_t numChannels, const std::int32_t index) const
    {
        const auto sample = static_cast<float>(phaseSin_ * level_);
        for (std::int32_t channel = 0; channel < numChannels; ++channel)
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
    for (std::int32_t voice = 0; voice < kVoiceCount; ++voice)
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
