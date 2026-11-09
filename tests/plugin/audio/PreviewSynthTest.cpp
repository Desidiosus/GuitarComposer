// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/PreviewSynth.h"

#include "engine/theory/Constants.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <cmath>
#include <cstdint>
#include <ranges>
#include <span>
#include <vector>

using namespace guitarcomposer::plugin;

namespace
{

constexpr double kSampleRate = 48000.0;
constexpr std::int32_t kBlockSize = 512;
constexpr float kVelocity = 100.0f / guitarcomposer::theory::kHighestMidiVelocity;
constexpr double kPeakLevel = kVelocity * kFullVelocityLevel;

std::int32_t blocksLasting(const double seconds)
{
    return static_cast<std::int32_t>(std::ceil(seconds * kSampleRate / kBlockSize));
}

std::vector<float> render(const std::int32_t note, const std::int32_t heldBlocks, const std::int32_t releaseBlocks)
{
    PreviewSynth synth;
    synth.prepare(kSampleRate);
    juce::AudioBuffer<float> buffer(1, kBlockSize);
    std::vector<float> output;
    for (std::int32_t block = 0; block < heldBlocks + releaseBlocks; ++block)
    {
        juce::MidiBuffer midi;
        if (block == 0)
        {
            midi.addEvent(juce::MidiMessage::noteOn(1, note, kVelocity), 0);
        }
        if (block == heldBlocks)
        {
            midi.addEvent(juce::MidiMessage::noteOff(1, note), 0);
        }
        buffer.clear();
        synth.render(buffer, midi);
        output.insert(output.end(), buffer.getReadPointer(0), buffer.getReadPointer(0) + kBlockSize);
    }
    return output;
}

std::int32_t risingZeroCrossings(const std::vector<float>& samples)
{
    std::int32_t crossings = 0;
    for (std::size_t index = 1; index < samples.size(); ++index)
    {
        if (samples[index - 1] < 0.0f && samples[index] >= 0.0f)
        {
            ++crossings;
        }
    }
    return crossings;
}

float peak(const auto& samples)
{
    return std::ranges::max(samples | std::views::transform([](const float sample) { return std::abs(sample); }));
}

} // namespace

TEST_CASE("the preview synth plays each note at its pitch", "[synth]")
{
    const std::int32_t note = GENERATE(21, 57, 69, 108);
    const std::int32_t blocks = blocksLasting(10.0);
    const auto samples = render(note, blocks, 0);

    const double seconds = blocks * kBlockSize / kSampleRate;
    const double expected = juce::MidiMessage::getMidiNoteInHertz(note) * seconds;
    INFO("note " << note);
    CHECK(std::abs(risingZeroCrossings(samples) - expected) <= 1.0);
}

TEST_CASE("a held note keeps a steady level over a long render", "[synth]")
{
    const auto samples = render(69, blocksLasting(60.0), 0);
    constexpr auto kOneSecond = static_cast<std::size_t>(kSampleRate);
    const auto first = std::span(samples).first(kOneSecond);
    const auto last = std::span(samples).last(kOneSecond);

    CHECK(std::abs(peak(first) - kPeakLevel) < kPeakLevel * 1e-3);
    CHECK(std::abs(peak(last) - kPeakLevel) < kPeakLevel * 1e-3);
}

TEST_CASE("the preview synth starts and releases without clicks", "[synth]")
{
    constexpr std::int32_t kNote = 81;
    const auto samples = render(kNote, 20, 40);

    const double phaseStep =
        juce::MathConstants<double>::twoPi * juce::MidiMessage::getMidiNoteInHertz(kNote) / kSampleRate;
    float largestStep = std::abs(samples.front());
    for (std::size_t index = 1; index < samples.size(); ++index)
    {
        largestStep = std::max(largestStep, std::abs(samples[index] - samples[index - 1]));
    }
    CHECK(largestStep <= kPeakLevel * phaseStep * 1.001);
    CHECK(peak(std::span(samples).last(kBlockSize)) <= 0.0f);
}
