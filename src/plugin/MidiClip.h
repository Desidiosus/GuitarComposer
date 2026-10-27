// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <vector>

namespace guitarcomposer::plugin
{

constexpr int kClipChannel = 1;
constexpr juce::uint8 kClipVelocity = 96;
constexpr double kFallbackBpm = 120.0;

struct ClipSpan
{
    double startBeats = 0.0;
    double lengthBeats = 0.0;
};

struct MidiClip
{
    juce::String name;
    std::vector<std::vector<int>> chords;
    double beatsPerChord = 2.0;
    // One span per chord. Without spans the chords play beatsPerChord apart.
    std::vector<ClipSpan> spans{};
};

struct TimedChord
{
    std::vector<int> notes;
    ClipSpan span;
};

std::vector<TimedChord> timedChords(const MidiClip& clip);

std::vector<int> playableNotes(const std::vector<int>& notes);

juce::MidiFile toMidiFile(const MidiClip& clip, double bpm);

} // namespace guitarcomposer::plugin
