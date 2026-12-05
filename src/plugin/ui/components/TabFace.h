// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Palette.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

enum class TabLook
{
    Open,
    Selected,
    Closed,
    Hovered
};

/// The open tab reaches Metrics::kOpenTabOverlap below \p bounds, into the panel it opens.
juce::Rectangle<float> tabShapeArea(juce::Rectangle<float> bounds, TabLook look);
juce::Path topRoundedTab(juce::Rectangle<float> area);
juce::Rectangle<float> tabOutlineArea(juce::Rectangle<float> area, float lineWidth);
juce::Colour tabFill(const Palette& palette, TabLook look);
/// \p area is the tab's shape from tabShapeArea().
void paintTabFace(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> area, TabLook look,
                  float lineWidth);
void paintTabName(juce::Graphics& g, const juce::Component& component, const juce::String& name,
                  juce::Rectangle<float> area, TabLook look);

} // namespace guitarcomposer::plugin
