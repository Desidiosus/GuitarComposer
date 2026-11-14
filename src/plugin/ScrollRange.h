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

enum class KeptEdge : std::uint8_t
{
    Left,
    Right
};

/// Returns the view's new left edge. The view stays put if \p range is already visible, and otherwise moves just
/// far enough to show it. If the range is wider than the view, its \p kept edge stays in view.
inline float scrolledToShow(const float viewLeft, const float viewWidth, const XRange range,
                            const KeptEdge kept = KeptEdge::Left)
{
    if (range.right - range.left > viewWidth)
    {
        return kept == KeptEdge::Left ? range.left : range.right - viewWidth;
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
