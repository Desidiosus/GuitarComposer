// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/midi/MidiClip.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

inline constexpr std::int32_t kDragStartDistance = 6;

enum class ClipDragEvent
{
    Started,
    Finished,
    WriteFailed,
    NotStarted
};

/// ClipDragEvent::Finished can arrive after this returns. It is dropped if \p source is gone by then.
void dragClipOut(const MidiClip& clip, double bpm, juce::Component& source, std::function<void(ClipDragEvent)> onEvent);

} // namespace guitarcomposer::plugin
