// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace guitarcomposer::plugin
{

struct XRange
{
    float left = 0.0f;
    float right = 0.0f;
};

enum class PreferredEdge : std::uint8_t
{
    Left,
    Right
};

/// Returns the view's new left edge.
inline float scrolledIntoView(const float viewLeft, const float viewWidth, const XRange range,
                              const PreferredEdge preferred = PreferredEdge::Left)
{
    if (range.right - range.left > viewWidth)
    {
        return preferred == PreferredEdge::Left ? range.left : range.right - viewWidth;
    }
    if (range.left < viewLeft)
    {
        return range.left;
    }
    if (range.right > viewLeft + viewWidth)
    {
        return range.right - viewWidth;
    }
    return viewLeft;
}

} // namespace guitarcomposer::plugin
