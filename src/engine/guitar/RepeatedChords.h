// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/chords/Chord.h"

#include <algorithm>
#include <cstddef>
#include <type_traits>
#include <vector>

namespace guitarcomposer::guitar
{

template <typename Compute> auto perChordReusingRepeats(const std::vector<theory::Chord>& chords, Compute compute)
{
    std::vector<std::invoke_result_t<Compute&, const theory::Chord&>> results;
    results.reserve(chords.size());
    for (auto chord = chords.begin(); chord != chords.end(); ++chord)
    {
        const auto earlier = std::find(chords.begin(), chord, *chord);
        results.push_back(earlier != chord ? results[static_cast<std::size_t>(earlier - chords.begin())]
                                           : compute(*chord));
    }
    return results;
}

} // namespace guitarcomposer::guitar
