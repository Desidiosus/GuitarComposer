// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cmath>
#include <concepts>
#include <limits>

namespace guitarcomposer::math
{

// Wide enough for the rounding drift of a few hundred summed beat lengths, far below a MIDI tick.
inline constexpr int kAlmostEqualEpsilons = 128;

template <std::floating_point T>
constexpr bool almostEqual(const T a, const T b, const int epsilons = kAlmostEqualEpsilons)
{
    if (!std::isfinite(a) || !std::isfinite(b))
    {
        return std::isinf(a) && std::isinf(b) && std::signbit(a) == std::signbit(b);
    }
    const T scale = std::max({T{1}, std::abs(a), std::abs(b)});
    return std::abs(a - b) <= std::numeric_limits<T>::epsilon() * static_cast<T>(epsilons) * scale;
}

} // namespace guitarcomposer::math
