// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Constants.h"
#include "engine/theory/time/Meter.h"

#include <cstddef>
#include <cstdint>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <span>
#include <vector>

namespace guitarcomposer::plugin
{

constexpr std::int32_t kMidiChannelCount = 16;
constexpr std::size_t kChannelNoteCount = static_cast<std::size_t>(kMidiChannelCount) * theory::kMidiNoteCount;
constexpr std::int32_t kClipChannel = 1;
constexpr juce::uint8 kClipVelocity = 96;

/// \p channel counts from 1.
constexpr std::size_t channelNoteIndex(const std::int32_t channel, const std::int32_t note)
{
    return static_cast<std::size_t>((channel - 1) * theory::kMidiNoteCount + note);
}

struct ChordTiming
{
    double startBeats = 0.0;
    double lengthBeats = 0.0;
};

struct MidiClip
{
    juce::String name;
    std::vector<std::vector<std::int32_t>> chords;
    double beatsPerChord = 2.0;
    /// One timing per chord. Without timings the chords play MidiClip::beatsPerChord apart.
    std::vector<ChordTiming> timings{};
    theory::Meter meter{};
    /// The file ends here or at the last note, whichever is later.
    double lengthBeats = 0.0;
};

struct TimedChord
{
    std::vector<std::int32_t> notes;
    ChordTiming timing;
};

struct TimedMidiEvent
{
    double beat = 0.0;
    juce::MidiMessage message;
};

std::vector<TimedChord> timedChords(const MidiClip& clip);
std::vector<TimedMidiEvent> noteEvents(std::span<const TimedChord> chords);

std::vector<std::int32_t> playableNotes(const std::vector<std::int32_t>& notes);

juce::MidiFile toMidiFile(const MidiClip& clip, double bpm);

} // namespace guitarcomposer::plugin
