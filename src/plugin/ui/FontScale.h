// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/settings/UserSettings.h"

#include <cstdint>
#include <juce_core/juce_core.h>

namespace guitarcomposer::plugin
{

inline float fontScaleAt(const std::int32_t fontPercent)
{
    return static_cast<float>(fontPercent) / kWholePercent;
}

inline std::int32_t scaledPixels(const float pixels, const float fontScale)
{
    return juce::roundToInt(pixels * fontScale);
}

} // namespace guitarcomposer::plugin
