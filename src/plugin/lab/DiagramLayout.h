// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Shape.h"

#include <algorithm>

namespace guitarcomposer::plugin
{

inline constexpr int kMinimumDiagramRows = 4;

struct DiagramLayout
{
    int baseFret = guitar::kFirstFret;
    int rows = kMinimumDiagramRows;
};

inline DiagramLayout diagramLayout(const guitar::Shape& shape)
{
    const int highest = shape.highestFret().value_or(0);
    const int base =
        highest <= kMinimumDiagramRows ? guitar::kFirstFret : shape.lowestFret().value_or(guitar::kFirstFret);
    return DiagramLayout{.baseFret = base, .rows = std::max(kMinimumDiagramRows, highest - base + 1)};
}

} // namespace guitarcomposer::plugin
