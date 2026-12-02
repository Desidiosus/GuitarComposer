// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cmath>

namespace guitarcomposer::plugin
{

/// \p origin is where the drawing's zero lies in the window, in logical pixels.
inline float snappedToPixel(const float position, const float origin, const float scale)
{
    return std::round((origin + position) * scale) / scale - origin;
}

inline float wholePixels(const float size, const float scale)
{
    return std::max(1.0f, std::round(size * scale)) / scale;
}

/// Snaps a component's drawing to the device pixels of its window.
struct PixelGrid
{
    float scale = 1.0f;
    float originX = 0.0f;
    float originY = 0.0f;

    [[nodiscard]] float x(const float position) const { return snappedToPixel(position, originX, scale); }
    [[nodiscard]] float y(const float position) const { return snappedToPixel(position, originY, scale); }
    [[nodiscard]] float size(const float logical) const { return wholePixels(logical, scale); }
};

} // namespace guitarcomposer::plugin
