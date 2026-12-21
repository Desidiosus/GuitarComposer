// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ChordBlockFit.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

constexpr float kBeatsOfABeatBlock = 1.0f;
constexpr float kBeatsOfAHalfBarBlock = 2.0f;
constexpr float kMaxCornerToWidthRatio = 0.25f;

float widthAt(const BlockTextWidths& widths, const NameSize size)
{
    return widths.name[std::to_underlying(size)];
}

bool numeralFits(const BlockTextWidths& widths, const float uprightLength)
{
    return widths.numeral > 0 && widths.numeral <= uprightLength;
}

NameFit truncatedName(const float uprightLength, const BlockSizes& sizes, const BlockTextWidths& widths)
{
    if (sizes.rotatedLength > uprightLength)
    {
        return {.size = NameSize::Small, .rotated = true, .truncated = true};
    }
    return {.size = NameSize::Small, .truncated = true, .numeral = numeralFits(widths, uprightLength)};
}

} // namespace

float blockSidePadding(const float blockWidth, const float beatWidth, const BlockPaddings& paddings)
{
    const auto beats = std::round(blockWidth / beatWidth);
    if (beats <= kBeatsOfABeatBlock)
    {
        return paddings.beat;
    }
    return beats <= kBeatsOfAHalfBarBlock ? paddings.halfBar : paddings.bar;
}

std::optional<NameFit> fitName(const BlockSizes& sizes, const BlockTextWidths& widths)
{
    if (sizes.blockWidth < sizes.nameMinWidth)
    {
        return std::nullopt;
    }
    const float uprightLength = sizes.blockWidth - 2 * sizes.sidePadding;
    const bool narrow = sizes.blockWidth < sizes.narrowWidth;
    for (const auto size : kNameSizes)
    {
        const float width = widthAt(widths, size);
        if (width <= uprightLength)
        {
            return NameFit{.size = size, .numeral = numeralFits(widths, uprightLength)};
        }
        if (width <= sizes.rotatedLength && (!narrow || size == NameSize::Small))
        {
            return NameFit{.size = size, .rotated = true};
        }
    }
    return truncatedName(uprightLength, sizes, widths);
}

float blockCornerRadius(const float blockWidth, const float maxRadius)
{
    return std::min(maxRadius, blockWidth * kMaxCornerToWidthRatio);
}

bool hasRingOutside(const float blockWidth, const float narrowWidth)
{
    return blockWidth < narrowWidth;
}

} // namespace guitarcomposer::plugin
