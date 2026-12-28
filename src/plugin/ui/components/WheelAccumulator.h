// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <juce_core/juce_core.h>

namespace guitarcomposer::plugin
{

#if JUCE_WINDOWS
inline constexpr float kNotchDistance = 60.0f / 256.0f;
#else
inline constexpr float kNotchDistance = 50.0f / 256.0f;
#endif

class WheelAccumulator
{
  public:
    /// Returns the steps that \p distance completes.
    [[nodiscard]] std::int32_t addDistance(const float distance)
    {
        remainder_ += distance;
        const auto steps = static_cast<std::int32_t>(remainder_ / kNotchDistance);
        remainder_ -= static_cast<float>(steps) * kNotchDistance;
        return steps;
    }

  private:
    float remainder_ = 0.0f;
};

} // namespace guitarcomposer::plugin
