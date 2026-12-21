// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/instrument/Profile.h"

#include <algorithm>
#include <cstdint>

namespace guitarcomposer::guitar
{

FretRange FretRange::clamped() const
{
    const std::int32_t clampedLow = std::clamp(low, 0, kFretLimit - kMinFretRangeSize + 1);
    return {.low = clampedLow, .high = std::clamp(high, clampedLow + kMinFretRangeSize - 1, kFretLimit)};
}

Profile Profile::clamped() const
{
    Profile result = *this;
    result.highestFret = std::clamp(highestFret, 1, kFretLimit);
    result.capo = std::clamp(capo, 0, result.highestFret - 1);
    result.maxSpan = std::clamp(maxSpan, kMinSpan, kMaxSpan);
    result.maxFingers = std::clamp(maxFingers, 1, kHandFingers);
    if (auto& fretRange = result.preferences.fretRange)
    {
        fretRange = fretRange->clamped();
    }
    return result;
}

std::int32_t Profile::minSoundingStrings() const
{
    return preferences.partialShapes ? kMinSoundingStrings
                                     : std::max(kMinSoundingStrings, tuning.stringCount() - kUnplayedStringsAllowed);
}

} // namespace guitarcomposer::guitar
