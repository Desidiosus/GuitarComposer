// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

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

} // namespace guitarcomposer::plugin
