// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/ShapeGenerator.h"

#include <optional>
#include <vector>

namespace guitarcomposer::guitar
{

inline constexpr int kDefaultHighestCapo = 7;

struct CapoOption
{
    int capo = 0;
    double total = 0.0;
    // Each chord as fingered under the capo, with its best shape when one fits.
    std::vector<theory::Chord> chords;
    std::vector<std::optional<RankedShape>> shapes;

    [[nodiscard]] bool playable() const;
};

theory::Chord chordUnderCapo(const theory::Chord& sounding, int capo);

// Tries every capo up to `highestCapo` in place of the profile's own, best option first.
std::vector<CapoOption> suggestCapo(const std::vector<theory::Chord>& chords, const Profile& profile,
                                    const ShapeSources& sources, int highestCapo = kDefaultHighestCapo);

} // namespace guitarcomposer::guitar
