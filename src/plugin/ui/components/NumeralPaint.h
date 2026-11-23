// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/harmony/Roman.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

void paintNumeral(juce::Graphics& g, const theory::NumeralText& numeral, juce::Rectangle<float> area,
                  const juce::Font& font, juce::Justification justification);

} // namespace guitarcomposer::plugin
