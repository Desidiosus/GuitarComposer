// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/chords/ScaleFit.h"
#include "plugin/ui/Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace guitarcomposer::plugin
{

inline constexpr float kSelectionWidth = 2.0f;

struct ChordColours
{
    juce::Colour fill;
    juce::Colour name;
    juce::Colour numeral;
    juce::Colour hoverFill{};
    std::optional<juce::Colour> outline{};
};

ChordColours chordColours(const Palette& palette, ScaleFit fit);

void paintSelectionRing(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> area, float cornerRadius,
                        const PixelGrid& pixels);
void paintSelectionRectangle(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> area,
                             const PixelGrid& pixels);
void fillDragBorder(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> area, float cornerRadius,
                    float edgeWidth);

} // namespace guitarcomposer::plugin
