// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/Profile.h"

#include <algorithm>

namespace guitarcomposer::guitar
{

Profile Profile::clamped() const
{
    Profile result = *this;
    result.highestFret = std::clamp(highestFret, 1, kFretLimit);
    result.capo = std::clamp(capo, 0, result.highestFret - 1);
    result.maxSpan = std::clamp(maxSpan, kMinSpan, kMaxSpan);
    result.maxFingers = std::clamp(maxFingers, 1, kHandFingers);
    if (auto& region = result.preferences.region)
    {
        region->low = std::clamp(region->low, 0, kFretLimit);
        region->high = std::clamp(region->high, region->low, kFretLimit);
    }
    return result;
}

int Profile::minSoundingStrings() const
{
    return preferences.partialShapes
               ? kMinSoundingStrings
               : std::max(kMinSoundingStrings, tuning.stringCount() - kUnplayedStringsAllowed);
}

} // namespace guitarcomposer::guitar
