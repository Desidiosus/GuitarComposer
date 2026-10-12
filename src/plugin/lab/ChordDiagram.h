// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Fingering.h"
#include "engine/guitar/Shape.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

void drawChordDiagram(juce::Graphics& g, juce::Rectangle<float> bounds, const guitar::Shape& shape,
                      const guitar::Fingering& fingering, bool mirrored, juce::Colour ink,
                      juce::Colour background);

} // namespace guitarcomposer::plugin
