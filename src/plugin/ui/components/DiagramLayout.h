// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/shapes/Fingering.h"
#include "engine/guitar/shapes/Shape.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace guitarcomposer::plugin
{

inline constexpr std::int32_t kMinimumDiagramRows = 5;

struct DiagramLayout
{
    std::int32_t baseFret = guitar::kFirstFret;
    std::int32_t rows = kMinimumDiagramRows;
};

inline DiagramLayout diagramLayout(const guitar::Shape& shape, const bool showPosition = true)
{
    const std::int32_t highest = shape.highestFret().value_or(0);
    const std::int32_t base = showPosition && highest <= kMinimumDiagramRows
                                  ? guitar::kFirstFret
                                  : shape.lowestFret().value_or(guitar::kFirstFret);
    return DiagramLayout{.baseFret = base, .rows = std::max(kMinimumDiagramRows, highest - base + 1)};
}

/// \p origin is where the drawing's zero lies in the window, in logical pixels.
inline float snappedToPixel(const float position, const float origin, const float scale)
{
    return std::round((origin + position) * scale) / scale - origin;
}

inline float wholePixels(const float size, const float scale)
{
    return std::max(1.0f, std::round(size * scale)) / scale;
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
