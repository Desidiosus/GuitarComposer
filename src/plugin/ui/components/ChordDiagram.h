// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/shapes/Fingering.h"
#include "engine/guitar/shapes/Shape.h"
#include "plugin/ui/components/DiagramLayout.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>
#include <span>

namespace guitarcomposer::plugin
{

struct Palette;

struct DiagramStyle
{
    juce::Colour lines;
    juce::Colour nut;
    juce::Colour foreground;
    juce::Colour root;
    juce::Colour background;
    bool mirrored = false;
    bool positionVisible = true;
    std::span<const std::int32_t> rootStrings;
};

DiagramStyle diagramStyle(const Palette& palette, juce::Colour background);

float chordDiagramHeight(const juce::Component& component, float width, const guitar::Shape& shape,
                         bool positionVisible);

DiagramFrame chordDiagramFrame(const juce::Component& component, juce::Rectangle<float> bounds,
                               const guitar::Shape& shape, bool positionVisible);

/// \p component is the one \p g paints into. Its place in the window keeps the lines on whole pixels.
void drawChordDiagram(juce::Graphics& g, const juce::Component& component, juce::Rectangle<float> bounds,
                      const guitar::Shape& shape, const guitar::Fingering& fingering, const DiagramStyle& style);

} // namespace guitarcomposer::plugin
