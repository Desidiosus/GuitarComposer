// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace guitarcomposer::plugin
{

inline constexpr juce::uint8 kFirstSystemStatus = 0xf0;

/// SysEx messages can be any length, so copying one may allocate memory on the audio thread.
inline bool isChannelMessage(const juce::MidiMessageMetadata& event)
{
    return event.data[0] < kFirstSystemStatus;
}

} // namespace guitarcomposer::plugin
