// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/ChordDiagram.h"

#include "plugin/ui/Theme.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace guitarcomposer::plugin
{
namespace
{

constexpr float kMarkerDistanceAboveNut = 8.5f;
constexpr float kMutedMarkerSize = 7.0f;
constexpr float kOpenMarkerSize = 8.0f;
constexpr float kMarkerLineWidth = 1.3f;
constexpr float kOpenRootLineWidth = 2.0f;
constexpr float kOpenRootCornerRadius = 1.5f;
constexpr float kRootCornerRadius = 3.0f;
constexpr float kNutOverhang = 1.0f;
constexpr float kFretNumberGap = 2.0f;

struct DiagramGrid
{
    juce::Rectangle<float> area;
    float fretNumbersLeft = 0.0f;
    std::int32_t strings = 0;
    std::int32_t baseFret = guitar::kFirstFret;
    std::int32_t rows = kMinimumDiagramRows;
    bool mirrored = false;
    bool positionVisible = true;
    float scale = 1.0f;
    PixelGrid pixels;

    [[nodiscard]] float scaled(const float size) const { return size * scale; }

    [[nodiscard]] juce::Rectangle<float> squareAt(const float size, const juce::Point<float> centre) const
    {
        return juce::Rectangle(scaled(size), scaled(size)).withCentre(centre);
    }

    [[nodiscard]] float stringGap() const { return area.getWidth() / static_cast<float>(strings - 1); }
    [[nodiscard]] float rowHeight() const { return area.getHeight() / static_cast<float>(rows); }
    [[nodiscard]] float lineWidth() const { return pixels.size(Metrics::kOutlineWidth); }

    [[nodiscard]] float lineCentreX(const float x) const { return pixels.x(x) + lineWidth() / 2.0f; }

    [[nodiscard]] float lineCentreY(const float y) const { return pixels.y(y) + lineWidth() / 2.0f; }

    [[nodiscard]] float columnX(const std::int32_t column) const
    {
        return lineCentreX(area.getX() + stringGap() * static_cast<float>(column));
    }

    [[nodiscard]] float stringX(const std::int32_t string) const
    {
        return columnX(mirrored ? strings - 1 - string : string);
    }

    [[nodiscard]] float fretY(const std::int32_t row) const
    {
        return lineCentreY(area.getY() + rowHeight() * static_cast<float>(row));
    }

    [[nodiscard]] float left() const { return columnX(0) - lineWidth() / 2.0f; }
    [[nodiscard]] float right() const { return columnX(strings - 1) + lineWidth() / 2.0f; }
    [[nodiscard]] float top() const { return fretY(0) - lineWidth() / 2.0f; }
    [[nodiscard]] float bottom() const { return fretY(rows) + lineWidth() / 2.0f; }

    [[nodiscard]] float rowCentre(const std::int32_t fret) const
    {
        const std::int32_t row = fret - baseFret;
        return (fretY(row) + fretY(row + 1)) / 2.0f;
    }

    [[nodiscard]] juce::Point<float> markerAbove(const std::int32_t string) const
    {
        return {stringX(string), fretY(0) - scaled(kMarkerDistanceAboveNut)};
    }

    [[nodiscard]] juce::Rectangle<float> noteAt(const std::int32_t string, const std::int32_t fret,
                                                const float size) const
    {
        return squareAt(size, {stringX(string), rowCentre(fret)});
    }

    [[nodiscard]] juce::Rectangle<float> fingerAt(const std::int32_t string, const std::int32_t fret) const
    {
        return noteAt(string, fret, Metrics::kDiagramFingerSize);
    }
};

DiagramGrid gridFor(const juce::Graphics& g, const juce::Component& component, const juce::Rectangle<float> bounds,
                    const guitar::Shape& shape, const DiagramStyle& style)
{
    const auto [baseFret, rows] = diagramLayout(shape, style.positionVisible);
    const auto frame = chordDiagramFrame(component, bounds, shape, style.positionVisible);
    return DiagramGrid{.area = {frame.gridLeft, frame.gridTop, frame.gridWidth, frame.gridHeight},
                       .fretNumbersLeft = frame.fretNumbersLeft,
                       .strings = shape.stringCount(),
                       .baseFret = baseFret,
                       .rows = rows,
                       .mirrored = style.mirrored,
                       .positionVisible = style.positionVisible,
                       .scale = fontScaleOf(component),
                       .pixels = pixelGridOf(g, component)};
}

void drawGrid(juce::Graphics& g, const DiagramGrid& grid, const DiagramStyle& style)
{
    const float lineWidth = grid.lineWidth();
    g.setColour(style.lines);
    for (std::int32_t column = 0; column < grid.strings; ++column)
    {
        const float left = grid.columnX(column) - lineWidth / 2.0f;
        g.fillRect(juce::Rectangle<float>::leftTopRightBottom(left, grid.top(), left + lineWidth, grid.bottom()));
    }
    for (std::int32_t row = 0; row <= grid.rows; ++row)
    {
        const float top = grid.fretY(row) - lineWidth / 2.0f;
        g.fillRect(juce::Rectangle<float>::leftTopRightBottom(grid.left(), top, grid.right(), top + lineWidth));
    }
}

void drawNut(juce::Graphics& g, const DiagramGrid& grid, const DiagramStyle& style)
{
    if (!grid.positionVisible || grid.baseFret != guitar::kFirstFret)
    {
        return;
    }
    const float overhang = grid.pixels.size(grid.scaled(kNutOverhang));
    const float nutWidth = grid.scaled(Metrics::kDiagramNutWidth);
    const float rise = grid.pixels.size((nutWidth - Metrics::kOutlineWidth) / 2.0f);
    const float top = grid.top() - rise;
    g.setColour(style.nut);
    g.fillRect(juce::Rectangle<float>::leftTopRightBottom(grid.left() - overhang, top, grid.right() + overhang,
                                                          top + grid.pixels.size(nutWidth)));
}

void drawBaseFret(juce::Graphics& g, const juce::Component& component, const DiagramGrid& grid,
                  const DiagramStyle& style)
{
    if (!grid.positionVisible || grid.baseFret == guitar::kFirstFret)
    {
        return;
    }
    const float numberRight = grid.columnX(0) - grid.scaled(Metrics::kDiagramFingerSize / 2.0f + kFretNumberGap);
    const auto firstRow =
        juce::Rectangle<float>::leftTopRightBottom(grid.fretNumbersLeft, grid.fretY(0), numberRight, grid.fretY(1));
    g.setColour(style.foreground);
    g.setFont(smallFont(component));
    g.drawText(juce::String(grid.baseFret), firstRow, juce::Justification::centredRight);
}

void drawBarres(juce::Graphics& g, const DiagramGrid& grid, const guitar::Shape& shape,
                const guitar::Fingering& fingering, const DiagramStyle& style)
{
    g.setColour(style.foreground);
    for (const auto& barre : fingering.barres)
    {
        const std::int32_t fret = barreFret(shape, barre);
        const auto first = grid.fingerAt(barre.firstString, fret);
        const auto last = grid.fingerAt(barre.lastString, fret);
        g.fillRoundedRectangle(first.getUnion(last), grid.scaled(Metrics::kDiagramFingerSize / 2.0f));
    }
}

void drawMutedMarker(const juce::Graphics& g, const DiagramGrid& grid, const juce::Point<float> centre)
{
    const auto cross = grid.squareAt(kMutedMarkerSize, centre);
    g.drawLine({cross.getTopLeft(), cross.getBottomRight()}, grid.scaled(kMarkerLineWidth));
    g.drawLine({cross.getTopRight(), cross.getBottomLeft()}, grid.scaled(kMarkerLineWidth));
}

void drawOpenMarker(const juce::Graphics& g, const DiagramGrid& grid, const juce::Point<float> centre)
{
    g.drawEllipse(grid.squareAt(kOpenMarkerSize, centre), grid.scaled(kMarkerLineWidth));
}

void drawOpenRootMarker(const juce::Graphics& g, const DiagramGrid& grid, const juce::Point<float> centre)
{
    g.drawRoundedRectangle(grid.squareAt(kOpenMarkerSize, centre), grid.scaled(kOpenRootCornerRadius),
                           grid.scaled(kOpenRootLineWidth));
}

bool isRoot(const DiagramStyle& style, const std::int32_t string)
{
    return std::ranges::contains(style.rootStrings, string);
}

void drawStringMarkers(juce::Graphics& g, const DiagramGrid& grid, const guitar::Shape& shape,
                       const DiagramStyle& style)
{
    for (std::int32_t string = 0; string < grid.strings; ++string)
    {
        const auto centre = grid.markerAbove(string);
        if (const std::int32_t fret = shape.fretOn(string); fret == guitar::kMutedString)
        {
            g.setColour(style.foreground);
            drawMutedMarker(g, grid, centre);
        }
        else if (fret == 0 && isRoot(style, string))
        {
            g.setColour(style.root);
            drawOpenRootMarker(g, grid, centre);
        }
        else if (fret == 0)
        {
            g.setColour(style.foreground);
            drawOpenMarker(g, grid, centre);
        }
    }
}

std::int32_t fingerOn(const guitar::Fingering& fingering, const std::int32_t string)
{
    const auto index = static_cast<std::size_t>(string);
    return index < fingering.fingers.size() ? fingering.fingers[index] : 0;
}

void drawRoot(juce::Graphics& g, const DiagramGrid& grid, const juce::Rectangle<float> square, const bool underBarre,
              const DiagramStyle& style)
{
    g.setColour(style.root);
    g.fillRoundedRectangle(square, grid.scaled(kRootCornerRadius));
    if (underBarre)
    {
        g.setColour(style.background);
        g.drawRoundedRectangle(square, grid.scaled(kRootCornerRadius), grid.scaled(Metrics::kDiagramRootLineWidth));
    }
}

void drawFingers(juce::Graphics& g, const juce::Component& component, const DiagramGrid& grid,
                 const guitar::Shape& shape, const guitar::Fingering& fingering, const DiagramStyle& style)
{
    g.setFont(smallBoldFont(component));
    for (std::int32_t string = 0; string < grid.strings; ++string)
    {
        const std::int32_t fret = shape.fretOn(string);
        if (fret == guitar::kMutedString || fret == 0)
        {
            continue;
        }

        const auto dot = grid.fingerAt(string, fret);
        if (isRoot(style, string))
        {
            drawRoot(g, grid, grid.noteAt(string, fret, Metrics::kDiagramRootSize),
                     liesUnderBarre(shape, fingering, string), style);
        }
        else
        {
            g.setColour(style.foreground);
            g.fillEllipse(dot);
        }
        if (const std::int32_t finger = fingerOn(fingering, string); finger > 0)
        {
            g.setColour(style.background);
            g.drawText(juce::String(finger), dot, juce::Justification::centred);
        }
    }
}

} // namespace

DiagramStyle diagramStyle(const Palette& palette, const juce::Colour background)
{
    return {.lines = palette.popupOutline,
            .nut = palette.boneNut,
            .foreground = palette.secondaryText,
            .root = palette.text,
            .background = background,
            .mirrored = false,
            .positionVisible = true,
            .rootStrings = {}};
}

float chordDiagramHeight(const juce::Component& component, const float width, const guitar::Shape& shape,
                         const bool positionVisible)
{
    return diagramHeight(width, shape.stringCount(), diagramLayout(shape, positionVisible).rows,
                         fontScaleOf(component));
}

DiagramFrame chordDiagramFrame(const juce::Component& component, const juce::Rectangle<float> bounds,
                               const guitar::Shape& shape, const bool positionVisible)
{
    return frameDiagram(bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(), shape.stringCount(),
                        diagramLayout(shape, positionVisible).rows, fontScaleOf(component));
}

void drawChordDiagram(juce::Graphics& g, const juce::Component& component, const juce::Rectangle<float> bounds,
                      const guitar::Shape& shape, const guitar::Fingering& fingering, const DiagramStyle& style)
{
    if (shape.stringCount() < 2)
    {
        return;
    }

    const auto grid = gridFor(g, component, bounds, shape, style);
    drawGrid(g, grid, style);
    drawNut(g, grid, style);
    drawBaseFret(g, component, grid, style);
    drawBarres(g, grid, shape, fingering, style);
    drawStringMarkers(g, grid, shape, style);
    drawFingers(g, component, grid, shape, fingering, style);
}

} // namespace guitarcomposer::plugin
