// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/Chord.h"
#include "engine/theory/PitchClassSet.h"
#include "engine/theory/Scale.h"

#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::theory
{

struct ScaleFilters
{
    PitchClassSet requiredNotes{};
    std::vector<Chord> requiredChords{};
    std::optional<int> root{};
    std::string family{};
    std::string moodTag{};
    std::string nameSearch{};

    bool operator==(const ScaleFilters&) const = default;
};

struct ScaleMaterial
{
    PitchClassSet notes{};
    std::vector<Chord> chords{};
};

struct ScaleQuery
{
    ScaleMaterial material{};
    ScaleFilters filters{};
};

struct ScaleMatch
{
    Scale scale;
    PitchClassSet matchedNotes{};
    PitchClassSet otherNotes{};
    int fittingChords = 0;
    int evaluatedChords = 0;
    int tonicChords = 0;
    int dominantChords = 0;
    bool firstChordIsTonic = false;
    bool hasTonicNote = false;
    bool hasDominantNote = false;
};

std::vector<ScaleMatch> findScales(const ScaleQuery& query, const Catalogue& catalogue);

} // namespace guitarcomposer::theory
