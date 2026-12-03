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
constexpr float kMaxCornerShareOfWidth = 0.25f;

float widthAt(const BlockTextWidths& widths, const NameSize size)
{
    return widths.name[std::to_underlying(size)];
}

bool numeralFits(const BlockTextWidths& widths, const float uprightLength)
{
    return widths.numeral > 0 && widths.numeral <= uprightLength;
}

NameFit cutName(const float uprightLength, const NameRoom& room, const BlockTextWidths& widths)
{
    if (room.turnedLength > uprightLength)
    {
        return {.size = NameSize::Small, .turned = true, .cut = true};
    }
    return {.size = NameSize::Small, .cut = true, .numeral = numeralFits(widths, uprightLength)};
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

std::optional<NameFit> fitName(const NameRoom& room, const BlockTextWidths& widths)
{
    if (room.blockWidth < room.nameMinWidth)
    {
        return std::nullopt;
    }
    const float uprightLength = room.blockWidth - 2 * room.sidePadding;
    const bool narrow = room.blockWidth < room.narrowWidth;
    for (const auto size : kNameSizes)
    {
        const float width = widthAt(widths, size);
        if (width <= uprightLength)
        {
            return NameFit{.size = size, .numeral = numeralFits(widths, uprightLength)};
        }
        if (width <= room.turnedLength && (!narrow || size == NameSize::Small))
        {
            return NameFit{.size = size, .turned = true};
        }
    }
    return cutName(uprightLength, room, widths);
}

float blockCornerRadius(const float blockWidth, const float maxRadius)
{
    return std::min(maxRadius, blockWidth * kMaxCornerShareOfWidth);
}

bool hasRingOutside(const float blockWidth, const float narrowWidth)
{
    return blockWidth < narrowWidth;
}

} // namespace guitarcomposer::plugin
