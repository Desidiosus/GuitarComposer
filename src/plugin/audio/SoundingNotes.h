// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/audio/NoteSet.h"

#include <cstdint>
#include <juce_audio_basics/juce_audio_basics.h>

namespace guitarcomposer::plugin
{

class SoundingNotes
{
  public:
    /// A note that is already sounding gets struck again.
    void start(juce::MidiBuffer& output, std::int32_t note, std::int32_t sample);
    void stop(juce::MidiBuffer& output, std::int32_t note, std::int32_t sample);
    void start(juce::MidiBuffer& output, NoteSet notes);
    void stop(juce::MidiBuffer& output, NoteSet notes);
    void stopAll(juce::MidiBuffer& output);
    [[nodiscard]] NoteSet notes() const;

  private:
    NoteSet sounding_{};
};

} // namespace guitarcomposer::plugin
