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

struct PopupArrow
{
    /// From the popup's left edge.
    std::int32_t x = 0;
    bool pointsDown = false;

    bool operator==(const PopupArrow&) const = default;
};

enum class PopupEdge
{
    Left,
    Right
};

inline std::int32_t leftInsideWindow(const std::int32_t left, const std::int32_t width, const PopupRect window)
{
    return std::max(window.x, std::min(left, window.x + window.width - width));
}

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
    return {.x = leftInsideWindow(linedUp, width, window),
            .y = opensAbove ? above : below,
            .width = width,
            .height = height};
}

/// Opens under \p field when it doesn't fit above.
inline PopupRect placeOverField(const PopupRect field, const std::int32_t width, const std::int32_t height,
                                const std::int32_t gap, const PopupRect window)
{
    const std::int32_t above = field.y - gap - height;
    const std::int32_t below = field.y + field.height + gap;
    const std::int32_t centred = field.x + (field.width - width) / 2;
    return {.x = leftInsideWindow(centred, width, window),
            .y = above >= window.y ? above : below,
            .width = width,
            .height = height};
}

/// A popup pushed in from the window's edge points the arrow at the middle of \p field.
inline PopupArrow arrowTowards(const PopupRect field, const PopupRect popup, const std::int32_t arrowWidth,
                               const std::int32_t arrowStart)
{
    const std::int32_t underMiddle = field.x + field.width / 2 - arrowWidth / 2 - popup.x;
    const std::int32_t x = popup.x == field.x
                               ? arrowStart
                               : std::max(arrowStart, std::min(underMiddle, popup.width - arrowStart - arrowWidth));
    return {.x = x, .pointsDown = popup.y < field.y};
}

} // namespace guitarcomposer::plugin
