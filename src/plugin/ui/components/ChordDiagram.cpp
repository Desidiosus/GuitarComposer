// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/ChordDiagram.h"

#include "plugin/ui/components/DiagramLayout.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace guitarcomposer::plugin
{
namespace
{

constexpr float kMarkerHeight = 14.0f;
constexpr float kFretNumberWidth = 24.0f;
constexpr float kFretNumberGap = 3.0f;
constexpr float kFretNumberFontHeight = 12.0f;
constexpr float kPadding = 4.0f;
constexpr float kNutThickness = 4.0f;
constexpr float kFretThickness = 1.0f;
constexpr float kDotScale = 0.7f;
constexpr float kFingerFontScale = 0.8f;
constexpr float kMarkerInset = 3.0f;
constexpr float kOpenMarkerThickness = 1.2f;
constexpr float kOpenRootMarkerThickness = 2.0f;
constexpr float kFretToStringGap = 1.2f;
constexpr float kShortestFretToStringGap = 0.75f;

struct DiagramGrid
{
    juce::Rectangle<float> area;
    juce::Rectangle<float> markers;
    juce::Rectangle<float> fretNumbers;
    std::int32_t strings = 0;
    std::int32_t baseFret = guitar::kFirstFret;
    std::int32_t rows = kMinimumDiagramRows;
    bool mirrored = false;
    bool showPosition = true;

    [[nodiscard]] float stringGap() const { return area.getWidth() / static_cast<float>(strings - 1); }
    [[nodiscard]] float rowHeight() const { return area.getHeight() / static_cast<float>(rows); }
    [[nodiscard]] float dotSize() const { return std::min(stringGap(), rowHeight()) * kDotScale; }

    [[nodiscard]] float stringX(const std::int32_t string) const
    {
        const std::int32_t column = mirrored ? strings - 1 - string : string;
        return area.getX() + stringGap() * static_cast<float>(column);
    }

    [[nodiscard]] float rowCentre(const std::int32_t fret) const
    {
        return area.getY() + rowHeight() * (static_cast<float>(fret - baseFret) + 0.5f);
    }

    [[nodiscard]] juce::Rectangle<float> markerAbove(const std::int32_t string) const
    {
        return {stringX(string) - kMarkerHeight / 2.0f, markers.getY(), kMarkerHeight, kMarkerHeight};
    }

    [[nodiscard]] juce::Rectangle<float> dotAt(const std::int32_t string, const std::int32_t fret) const
    {
        const float dot = dotSize();
        return {stringX(string) - dot / 2.0f, rowCentre(fret) - dot / 2.0f, dot, dot};
    }
};

DiagramGrid gridFor(const juce::Rectangle<float> bounds, const guitar::Shape& shape, const DiagramStyle& style)
{
    const auto [baseFret, rows] = diagramLayout(shape, style.showPosition);
    auto room = bounds.reduced(kPadding);
    const auto fretNumbers = room.removeFromLeft(kFretNumberWidth);
    room.removeFromRight(kFretNumberWidth / 2.0f);
    const auto gaps = static_cast<float>(shape.stringCount() - 1);
    const auto fretRows = static_cast<float>(rows);
    const auto widestGap = room.getWidth() / gaps;
    const auto rowHeight = std::min(widestGap * kFretToStringGap, (room.getHeight() - kMarkerHeight) / fretRows);
    const auto stringGap = std::min(widestGap, rowHeight / kShortestFretToStringGap);
    auto area = room.withSizeKeepingCentre(stringGap * gaps, kMarkerHeight + rowHeight * fretRows);
    const auto markers = area.removeFromTop(kMarkerHeight);
    return DiagramGrid{.area = area,
                       .markers = markers,
                       .fretNumbers = fretNumbers,
                       .strings = shape.stringCount(),
                       .baseFret = baseFret,
                       .rows = rows,
                       .mirrored = style.mirrored,
                       .showPosition = style.showPosition};
}

std::int32_t fretOn(const guitar::Shape& shape, const std::int32_t string)
{
    return shape.frets[static_cast<std::size_t>(string)];
}

void drawGrid(const juce::Graphics& g, const DiagramGrid& grid)
{
    const auto& area = grid.area;
    for (std::int32_t string = 0; string < grid.strings; ++string)
    {
        g.drawVerticalLine(juce::roundToInt(grid.stringX(string)), area.getY(), area.getBottom());
    }
    for (std::int32_t row = 0; row <= grid.rows; ++row)
    {
        const float y = area.getY() + grid.rowHeight() * static_cast<float>(row);
        const bool isNut = row == 0 && grid.showPosition && grid.baseFret == guitar::kFirstFret;
        g.drawLine(area.getX(), y, area.getRight(), y, isNut ? kNutThickness : kFretThickness);
    }
}

void drawBaseFret(juce::Graphics& g, const DiagramGrid& grid)
{
    if (!grid.showPosition || grid.baseFret == guitar::kFirstFret)
    {
        return;
    }
    g.setFont(juce::FontOptions(kFretNumberFontHeight));
    const float numberRight = grid.area.getX() - grid.dotSize() / 2.0f - kFretNumberGap;
    g.drawText(juce::String(grid.baseFret),
               grid.fretNumbers.withRight(numberRight).withY(grid.area.getY()).withHeight(grid.rowHeight()),
               juce::Justification::centredRight);
}

void drawBarres(const juce::Graphics& g, const DiagramGrid& grid, const guitar::Shape& shape,
                const guitar::Fingering& fingering)
{
    for (const auto& barre : fingering.barres)
    {
        const auto first = grid.dotAt(barre.firstString, fretOn(shape, barre.firstString));
        const auto last = grid.dotAt(barre.lastString, fretOn(shape, barre.firstString));
        g.fillRoundedRectangle(first.getUnion(last), grid.dotSize() / 2.0f);
    }
}

void drawMutedMarker(const juce::Graphics& g, const juce::Rectangle<float> marker)
{
    const auto cross = marker.reduced(kMarkerInset);
    g.drawLine(cross.getX(), cross.getY(), cross.getRight(), cross.getBottom());
    g.drawLine(cross.getRight(), cross.getY(), cross.getX(), cross.getBottom());
}

void drawOpenMarker(const juce::Graphics& g, const juce::Rectangle<float> marker, const bool root)
{
    g.drawEllipse(marker.reduced(kMarkerInset), root ? kOpenRootMarkerThickness : kOpenMarkerThickness);
}

bool isRoot(const RootMarks& roots, const std::int32_t string)
{
    return std::ranges::contains(roots.strings, string);
}

void drawStringMarkers(juce::Graphics& g, const DiagramGrid& grid, const guitar::Shape& shape,
                       const DiagramStyle& style)
{
    const auto& roots = style.roots;
    for (std::int32_t string = 0; string < grid.strings; ++string)
    {
        if (const std::int32_t fret = fretOn(shape, string); fret == guitar::kMutedString)
        {
            g.setColour(style.ink);
            drawMutedMarker(g, grid.markerAbove(string));
        }
        else if (fret == 0)
        {
            g.setColour(isRoot(roots, string) ? roots.ink : style.ink);
            drawOpenMarker(g, grid.markerAbove(string), isRoot(roots, string));
        }
    }
}

std::int32_t fingerOn(const guitar::Fingering& fingering, const std::int32_t string)
{
    const auto index = static_cast<std::size_t>(string);
    return index < fingering.fingers.size() ? fingering.fingers[index] : 0;
}

void drawFingerings(juce::Graphics& g, const DiagramGrid& grid, const guitar::Shape& shape,
                    const guitar::Fingering& fingering, const DiagramStyle& style)
{
    const auto& roots = style.roots;
    g.setFont(juce::FontOptions(grid.dotSize() * kFingerFontScale, juce::Font::bold));
    for (std::int32_t string = 0; string < grid.strings; ++string)
    {
        const std::int32_t fret = fretOn(shape, string);
        if (fret == guitar::kMutedString || fret == 0)
        {
            continue;
        }

        const auto dot = grid.dotAt(string, fret);
        const auto root = isRoot(roots, string);
        g.setColour(root ? roots.ink : style.ink);
        g.fillEllipse(dot);
        if (const std::int32_t finger = fingerOn(fingering, string); finger > 0)
        {
            g.setColour(root ? roots.text : style.background);
            g.drawText(juce::String(finger), dot, juce::Justification::centred);
        }
    }
}

} // namespace

void drawChordDiagram(juce::Graphics& g, const juce::Rectangle<float> bounds, const guitar::Shape& shape,
                      const guitar::Fingering& fingering, const DiagramStyle& style)
{
    if (shape.stringCount() < 2)
    {
        return;
    }

    const auto grid = gridFor(bounds, shape, style);
    g.setColour(style.ink);
    drawGrid(g, grid);
    drawBaseFret(g, grid);
    drawBarres(g, grid, shape, fingering);
    drawStringMarkers(g, grid, shape, style);
    drawFingerings(g, grid, shape, fingering, style);
}

} // namespace guitarcomposer::plugin
