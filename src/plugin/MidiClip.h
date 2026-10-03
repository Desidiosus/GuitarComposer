// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_core/juce_core.h>
#include <vector>

namespace guitarcomposer::plugin
{

constexpr int kClipChannel = 1;
constexpr juce::uint8 kClipVelocity = 96;
constexpr double kFallbackBpm = 120.0;

struct MidiClip
{
    juce::String name;
    std::vector<std::vector<int>> chords;
    double beatsPerChord = 2.0;
};

} // namespace guitarcomposer::plugin
