// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/sketch/ScaleFit.h"
#include "plugin/ui/Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

struct ChordColours
{
    juce::Colour fill;
    juce::Colour name;
    juce::Colour numeral;
};

ChordColours chordColours(const Palette& palette, ScaleFit fit);

} // namespace guitarcomposer::plugin
