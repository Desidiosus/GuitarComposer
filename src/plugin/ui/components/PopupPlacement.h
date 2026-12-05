// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cstdint>

namespace guitarcomposer::plugin
{

struct PopupRect
{
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t width = 0;
    std::int32_t height = 0;

    bool operator==(const PopupRect&) const = default;
};

struct PopupNotch
{
    /// From the popup's left edge.
    std::int32_t x = 0;
    bool pointsDown = false;

    bool operator==(const PopupNotch&) const = default;
};

enum class PopupEdge
{
    Left,
    Right
};

/// Opens above \p field when it fits there but not below.
inline PopupRect placeUnderField(const PopupRect field, const std::int32_t width, const std::int32_t height,
                                 const PopupEdge edge, const std::int32_t gap, const PopupRect window)
{
    const std::int32_t below = field.y + field.height + gap;
    const std::int32_t above = field.y - gap - height;
    const bool fitsBelow = below + height <= window.y + window.height;
    const bool fitsAbove = above >= window.y;
    const bool opensAbove = fitsAbove && !fitsBelow;
    const std::int32_t linedUp = edge == PopupEdge::Left ? field.x : field.x + field.width - width;
    const std::int32_t x = std::max(window.x, std::min(linedUp, window.x + window.width - width));
    return {.x = x, .y = opensAbove ? above : below, .width = width, .height = height};
}

/// A popup pushed in from the window's edge points the notch at the middle of \p field.
inline PopupNotch notchTowards(const PopupRect field, const PopupRect popup, const std::int32_t notchWidth,
                               const std::int32_t notchStart)
{
    const std::int32_t underMiddle = field.x + field.width / 2 - notchWidth / 2 - popup.x;
    const std::int32_t x = popup.x == field.x
                               ? notchStart
                               : std::max(notchStart, std::min(underMiddle, popup.width - notchStart - notchWidth));
    return {.x = x, .pointsDown = popup.y < field.y};
}

} // namespace guitarcomposer::plugin
