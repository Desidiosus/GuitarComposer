// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Constants.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <juce_audio_basics/juce_audio_basics.h>

namespace guitarcomposer::plugin
{

class HeldNotes
{
  public:
    void track(const juce::MidiBuffer& midi);
    void releaseAll();
    [[nodiscard]] std::array<bool, theory::kMidiNoteCount> snapshot() const;

  private:
    static constexpr std::int32_t kNotesPerWord = 64;

    std::array<std::atomic<std::uint64_t>, theory::kMidiNoteCount / kNotesPerWord> words_{};
};

} // namespace guitarcomposer::plugin
