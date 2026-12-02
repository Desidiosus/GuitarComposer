// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/shapes/Fingering.h"
#include "engine/guitar/shapes/Shape.h"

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

inline DiagramLayout diagramLayout(const guitar::Shape& shape, const bool showPosition = true)
{
    const std::int32_t highest = shape.highestFret().value_or(0);
    const std::int32_t base = showPosition && highest <= kMinimumDiagramRows
                                  ? guitar::kFirstFret
                                  : shape.lowestFret().value_or(guitar::kFirstFret);
    return DiagramLayout{.baseFret = base, .rows = std::max(kMinimumDiagramRows, highest - base + 1)};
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
