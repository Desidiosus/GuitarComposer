// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/chords/ChordSelection.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

inline SelectMode selectModeOf(const juce::ModifierKeys& mods)
{
    if (mods.isCommandDown())
    {
        return SelectMode::Toggle;
    }
    return mods.isShiftDown() ? SelectMode::Extend : SelectMode::Only;
}

} // namespace guitarcomposer::plugin
