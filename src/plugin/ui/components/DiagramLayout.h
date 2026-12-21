// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/shapes/Fingering.h"
#include "engine/guitar/shapes/Shape.h"
#include "plugin/ui/Metrics.h"

#include <algorithm>
#include <cstdint>

namespace guitarcomposer::plugin
{

inline constexpr std::int32_t kMinimumDiagramRows = 5;

struct DiagramLayout
{
    std::int32_t baseFret = guitar::kFirstFret;
    std::int32_t rows = kMinimumDiagramRows;
};

inline DiagramLayout diagramLayout(const guitar::Shape& shape, const bool positionVisible = true)
{
    const std::int32_t highest = shape.highestFret().value_or(0);
    const std::int32_t base = positionVisible && highest <= kMinimumDiagramRows
                                  ? guitar::kFirstFret
                                  : shape.lowestFret().value_or(guitar::kFirstFret);
    return DiagramLayout{.baseFret = base, .rows = std::max(kMinimumDiagramRows, highest - base + 1)};
}

struct DiagramSpacing
{
    float stringGap = 0.0f;
    float fretHeight = 0.0f;
};

struct DiagramMargins
{
    float fretNumbersLeft = 0.0f;
    float left = 0.0f;
    float right = 0.0f;
    float top = 0.0f;
    float bottom = 0.0f;

    [[nodiscard]] float horizontal() const { return left + right; }
    [[nodiscard]] float vertical() const { return top + bottom; }
};

inline DiagramMargins diagramMargins(const float fontScale)
{
    const float padding = Metrics::kDiagramPadding * fontScale;
    const float fretNumbers = Metrics::kDiagramFretNumberWidth * fontScale;
    return {.fretNumbersLeft = padding,
            .left = padding + fretNumbers,
            .right = padding + fretNumbers / 2.0f,
            .top = padding + Metrics::kDiagramMarkerHeight * fontScale,
            .bottom = padding};
}

inline float widestStringGap(const float width, const std::int32_t strings, const DiagramMargins& margins)
{
    return (width - margins.horizontal()) / static_cast<float>(strings - 1);
}

inline DiagramSpacing fitDiagram(const float width, const float height, const std::int32_t strings,
                                 const std::int32_t rows, const DiagramMargins& margins)
{
    const float tallestFret = (height - margins.vertical()) / static_cast<float>(rows);
    const float stringGap =
        std::min(widestStringGap(width, strings, margins), tallestFret / Metrics::kDiagramFretToStringRatio);
    return {.stringGap = stringGap, .fretHeight = stringGap * Metrics::kDiagramFretToStringRatio};
}

inline DiagramSpacing fitDiagram(const float width, const float height, const std::int32_t strings,
                                 const std::int32_t rows, const float fontScale)
{
    return fitDiagram(width, height, strings, rows, diagramMargins(fontScale));
}

struct DiagramFrame
{
    float fretNumbersLeft = 0.0f;
    float gridLeft = 0.0f;
    float gridTop = 0.0f;
    float gridWidth = 0.0f;
    float gridHeight = 0.0f;

    [[nodiscard]] float gridCentreX() const { return gridLeft + gridWidth / 2.0f; }
};

inline DiagramFrame frameDiagram(const float x, const float y, const float width, const float height,
                                 const std::int32_t strings, const std::int32_t rows, const float fontScale)
{
    const auto margins = diagramMargins(fontScale);
    const auto spacing = fitDiagram(width, height, strings, rows, margins);
    const float gridWidth = spacing.stringGap * static_cast<float>(strings - 1);
    const float gridHeight = spacing.fretHeight * static_cast<float>(rows);
    return {.fretNumbersLeft = x + margins.fretNumbersLeft,
            .gridLeft = x + margins.left + (width - margins.horizontal() - gridWidth) / 2.0f,
            .gridTop = y + margins.top + (height - margins.vertical() - gridHeight) / 2.0f,
            .gridWidth = gridWidth,
            .gridHeight = gridHeight};
}

inline float diagramHeight(const float width, const std::int32_t strings, const std::int32_t rows,
                           const float fontScale)
{
    const auto margins = diagramMargins(fontScale);
    const float fretHeight = widestStringGap(width, strings, margins) * Metrics::kDiagramFretToStringRatio;
    return margins.vertical() + fretHeight * static_cast<float>(rows);
}

inline std::int32_t barreFret(const guitar::Shape& shape, const guitar::Barre& barre)
{
    return shape.fretOn(barre.firstString);
}

inline bool liesUnderBarre(const guitar::Shape& shape, const guitar::Fingering& fingering, const std::int32_t string)
{
    return std::ranges::any_of(fingering.barres,
                               [&](const guitar::Barre& barre)
                               {
                                   return string >= barre.firstString && string <= barre.lastString &&
                                          shape.fretOn(string) == barreFret(shape, barre);
                               });
}

} // namespace guitarcomposer::plugin
