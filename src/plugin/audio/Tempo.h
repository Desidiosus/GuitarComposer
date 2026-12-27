// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace guitarcomposer::plugin
{

inline constexpr double kFallbackBpm = 120.0;
inline constexpr double kSecondsPerMinute = 60.0;

constexpr double bpmOrFallback(const double hostBpm)
{
    return hostBpm > 0.0 ? hostBpm : kFallbackBpm;
}

constexpr double beatsIn(const double seconds, const double bpm)
{
    return seconds * bpm / kSecondsPerMinute;
}

} // namespace guitarcomposer::plugin
