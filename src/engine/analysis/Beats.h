// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cmath>

namespace guitarcomposer::analysis
{

inline constexpr double kBeatTolerance = 1e-9;

inline double floorSteps(const double span, const double step)
{
    return std::floor(span / step + kBeatTolerance);
}

inline double ceilSteps(const double span, const double step)
{
    return std::ceil(span / step - kBeatTolerance);
}

inline double roundSteps(const double span, const double step)
{
    return std::round(span / step + kBeatTolerance);
}

inline double firstGridLineFrom(const double beat, const double gridStep)
{
    return ceilSteps(beat, gridStep) * gridStep;
}

inline double nearestGridLine(const double beat, const double gridStep)
{
    return roundSteps(beat, gridStep) * gridStep;
}

inline double lastGridLineUpTo(const double beat, const double gridStep)
{
    return floorSteps(beat, gridStep) * gridStep;
}

} // namespace guitarcomposer::analysis
