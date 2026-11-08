// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Voicing.h"
#include "engine/theory/Constants.h"
#include "engine/theory/scales/Scale.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace guitarcomposer::plugin
{

inline constexpr auto kNoPosition = "No guitar shape, played as a block chord";
inline constexpr double kBeatsPerScaleNote = 0.5;

inline std::string noPositionLine(const std::string_view indent, const std::vector<std::string>& names,
                                  const std::vector<std::size_t>& unplaced)
{
    if (unplaced.empty())
    {
        return {};
    }
    std::string line = std::string(indent) + kNoPosition + ":";
    for (const auto index : unplaced)
    {
        line += " " + names[index];
    }
    return line + "\n";
}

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
