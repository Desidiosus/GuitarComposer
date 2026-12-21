// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Constants.h"
#include "plugin/midi/MidiClip.h"

#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <juce_audio_basics/juce_audio_basics.h>

namespace guitarcomposer::plugin
{

enum class NoteSource : std::uint8_t
{
    Input,
    Section,
    Audition
};

inline constexpr std::size_t kNoteSourceCount = 3;

/// A note stays on until every source that started it lets go.
class NoteMerge
{
  public:
    /// Events at the same sample go in NoteSource order, so the track's all-notes-off comes before a note-on.
    void merge(const juce::MidiBuffer& input, const juce::MidiBuffer& section, const juce::MidiBuffer& audition,
               juce::MidiBuffer& output);
    /// Call before merge() in the same block, so notes that start later in the block are still tracked.
    void panic(juce::MidiBuffer& output);

  private:
    using SourceMask = std::bitset<kNoteSourceCount>;

    void route(NoteSource source, const juce::MidiMessage& message, std::int32_t sample, juce::MidiBuffer& output);
    [[nodiscard]] SourceMask& sourceMaskOf(std::int32_t channel, std::int32_t note);
    void releaseChannel(std::int32_t channel);

    std::array<SourceMask, static_cast<std::size_t>(kMidiChannelCount) * theory::kMidiNoteCount> sourceMasks_{};
};

} // namespace guitarcomposer::plugin
