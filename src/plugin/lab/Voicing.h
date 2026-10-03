// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Chord.h"
#include "engine/theory/Constants.h"
#include "engine/theory/Scale.h"

#include <vector>

namespace guitarcomposer::plugin
{

inline constexpr int kBassRegister = theory::kMiddleC - 2 * theory::kSemitonesPerOctave;
inline constexpr int kChordRegister = theory::kMiddleC - theory::kSemitonesPerOctave;

inline std::vector<int> blockVoicing(const theory::Chord& chord)
{
    std::vector<int> notes;
    if (const auto bass = chord.bass())
    {
        notes.push_back(kBassRegister + bass->pitchClass());
    }
    const int root = kChordRegister + chord.root().pitchClass();
    for (const auto& interval : chord.formula())
    {
        notes.push_back(root + interval.semitones());
    }
    return notes;
}

inline std::vector<std::vector<int>> scaleRun(const theory::Scale& scale)
{
    const int tonic = theory::kMiddleC + scale.tonic().pitchClass();
    std::vector<std::vector<int>> run;
    for (const auto& interval : scale.type().formula)
    {
        run.push_back({tonic + interval.semitones()});
    }
    run.push_back({tonic + theory::kSemitonesPerOctave});
    return run;
}

} // namespace guitarcomposer::plugin
