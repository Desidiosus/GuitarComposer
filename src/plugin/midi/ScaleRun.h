// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Constants.h"
#include "engine/theory/scales/Scale.h"

#include <cstdint>
#include <vector>

namespace guitarcomposer::plugin
{

inline constexpr double kBeatsPerScaleNote = 0.5;

inline std::vector<std::vector<std::int32_t>> scaleRun(const theory::Scale& scale)
{
    const std::int32_t tonic = theory::kMiddleC + scale.tonic().pitchClass();
    std::vector<std::vector<std::int32_t>> run;
    for (const auto& interval : scale.type().formula)
    {
        run.push_back({tonic + interval.semitones()});
    }
    run.push_back({tonic + theory::kSemitonesPerOctave});
    return run;
}

} // namespace guitarcomposer::plugin
