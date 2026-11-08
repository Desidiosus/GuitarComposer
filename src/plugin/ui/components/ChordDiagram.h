// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/shapes/Fingering.h"
#include "engine/guitar/shapes/Shape.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>
#include <span>

namespace guitarcomposer::plugin
{

struct RootMarks
{
    std::span<const std::int32_t> strings;
    juce::Colour ink;
    juce::Colour text;
};

struct DiagramStyle
{
    juce::Colour ink;
    juce::Colour background;
    bool mirrored = false;
    bool showPosition = true;
    RootMarks roots;
};

void drawChordDiagram(juce::Graphics& g, juce::Rectangle<float> bounds, const guitar::Shape& shape,
                      const guitar::Fingering& fingering, const DiagramStyle& style);

} // namespace guitarcomposer::plugin
