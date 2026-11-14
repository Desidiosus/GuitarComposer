// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/guitar/FretboardNotes.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

/// \p size is the cursor's width and height in pixels.
juce::MouseCursor drawEditCursor(FretEdit edit, std::int32_t size);

} // namespace guitarcomposer::plugin
