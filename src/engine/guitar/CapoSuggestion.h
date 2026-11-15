// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/shapes/ShapeGenerator.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace guitarcomposer::guitar
{

inline constexpr std::int32_t kDefaultHighestCapo = 7;

struct CapoOption
{
    std::int32_t capo = 0;
    double total = 0.0;
    /// Each chord as fingered under the capo, with its best shape when one fits.
    std::vector<theory::Chord> chords;
    std::vector<std::optional<RankedShape>> shapes;

    [[nodiscard]] bool playable() const;
};

theory::Chord chordUnderCapo(const theory::Chord& sounding, std::int32_t capo);

/// Tries every capo up to \p highestCapo in place of the profile's own, best option first.
std::vector<CapoOption> suggestCapo(const std::vector<theory::Chord>& chords, const Profile& profile,
                                    const ShapeSources& sources, std::int32_t highestCapo = kDefaultHighestCapo);

} // namespace guitarcomposer::guitar
