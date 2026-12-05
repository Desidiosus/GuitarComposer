// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/ChordColours.h"

#include <optional>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

ChordColours onFill(const Palette& palette, const juce::Colour fill, const juce::Colour text,
                    const juce::Colour hoverFill, const std::optional<juce::Colour> outline = std::nullopt)
{
    return {.fill = fill,
            .name = text,
            .numeral = text.withAlpha(palette.numeralAlpha),
            .hoverFill = hoverFill,
            .outline = outline};
}

} // namespace

ChordColours chordColours(const Palette& palette, const ScaleFit fit)
{
    switch (fit)
    {
    case ScaleFit::Inside:
        return onFill(palette, palette.cream, palette.onCream, palette.creamHover);
    case ScaleFit::OneNoteOutside:
        return onFill(palette, palette.tan, palette.onTan, palette.tanHover);
    case ScaleFit::Outside:
        return onFill(palette, palette.umber, palette.onUmber, palette.umberHover, palette.umberOutline);
    }
    std::unreachable();
}

void fillLiftedEdge(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> area,
                    const float cornerRadius, const float edgeWidth)
{
    g.setColour(palette.rosewood);
    g.fillRoundedRectangle(area.expanded(edgeWidth), cornerRadius + edgeWidth);
}

} // namespace guitarcomposer::plugin
