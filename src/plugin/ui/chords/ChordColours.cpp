// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/ChordColours.h"

#include <optional>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr float kSelectionRectangleFillAlpha = 0.35f;

ChordColours chordColoursOn(const Palette& palette, const juce::Colour fill, const juce::Colour text,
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
        return chordColoursOn(palette, palette.insideScaleBlock, palette.onInsideScaleBlock,
                              palette.insideScaleBlockHover);
    case ScaleFit::OneNoteOutside:
        return chordColoursOn(palette, palette.oneNoteOutsideBlock, palette.onOneNoteOutsideBlock,
                              palette.oneNoteOutsideBlockHover);
    case ScaleFit::Outside:
        return chordColoursOn(palette, palette.outsideScaleBlock, palette.onOutsideScaleBlock,
                              palette.outsideScaleBlockHover, palette.outsideScaleBlockOutline);
    }
    std::unreachable();
}

void paintSelectionRing(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> area,
                        const float cornerRadius, const PixelGrid& pixels)
{
    const auto ringWidth = pixels.size(kSelectionWidth);
    g.setColour(palette.selectionRing);
    strokeInside(g, area, cornerRadius, ringWidth);
    g.setColour(palette.background);
    strokeInside(g, area.reduced(ringWidth), cornerRadius - ringWidth, pixels.size(Metrics::kOutlineWidth));
}

void paintSelectionRectangle(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> area,
                             const PixelGrid& pixels)
{
    const auto snapped = snappedToPixels(pixels, area);
    g.setColour(palette.toggleOn.withAlpha(kSelectionRectangleFillAlpha));
    g.fillRect(snapped);
    g.setColour(palette.toggleOn);
    g.drawRect(snapped, pixels.size(Metrics::kOutlineWidth));
}

void fillDragBorder(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> area,
                    const float cornerRadius, const float edgeWidth)
{
    g.setColour(palette.background);
    g.fillRoundedRectangle(area.expanded(edgeWidth), cornerRadius + edgeWidth);
}

} // namespace guitarcomposer::plugin
