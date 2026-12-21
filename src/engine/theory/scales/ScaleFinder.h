// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/chords/Chord.h"
#include "engine/theory/pitch/PitchClassSet.h"
#include "engine/theory/scales/Scale.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::theory
{

struct ScaleFilters
{
    PitchClassSet requiredNotes{};
    std::vector<Chord> requiredChords{};
    std::optional<std::int32_t> root{};
    std::string family{};
    std::string moodTag{};
    std::string nameSearch{};

    bool operator==(const ScaleFilters&) const = default;
};

struct ScaleInput
{
    PitchClassSet notes{};
    std::vector<Chord> chords{};
};

struct ScaleQuery
{
    ScaleInput input{};
    ScaleFilters filters{};
};

struct ScaleMatch
{
    Scale scale;
    PitchClassSet matchedNotes{};
    PitchClassSet otherNotes{};
    std::int32_t fittingChordCount = 0;
    std::int32_t evaluatedChordCount = 0;
    std::int32_t tonicChordCount = 0;
    std::int32_t dominantChordCount = 0;
    bool firstChordIsTonic = false;
    bool hasTonicNote = false;
    bool hasDominantNote = false;
};

std::vector<ScaleMatch> findScales(const ScaleQuery& query, const Catalogue& catalogue);

} // namespace guitarcomposer::theory
