// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Chord.h"

#include <vector>

namespace guitarcomposer::plugin
{

inline std::vector<int> blockVoicing(const theory::Chord& chord)
{
    std::vector<int> notes;
    if (const auto bass = chord.bass())
    {
        notes.push_back(36 + bass->pitchClass());
    }
    const int root = 48 + chord.root().pitchClass();
    for (const auto& interval : chord.formula())
    {
        notes.push_back(root + interval.semitones());
    }
    return notes;
}

} // namespace guitarcomposer::plugin
