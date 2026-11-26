// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/chords/Chord.h"
#include "engine/theory/scales/Scale.h"

#include <cstdint>
#include <vector>

namespace guitarcomposer::theory
{

enum class SuggestionPool : std::uint8_t
{
    InScale,
    Chromatic
};

enum class SuggestionSource : std::uint8_t
{
    Diatonic,
    Borrowed
};

struct Suggestion
{
    Chord chord;
    std::int32_t degree = 1;
    SuggestionSource source = SuggestionSource::Diatonic;
};

/// A \p songScale with fewer than seven notes suggests from its chordScaleOf().
std::vector<Suggestion> suggestNextChords(const Chord& seed, const Scale& songScale, SuggestionPool pool,
                                          const Catalogue& catalogue);

} // namespace guitarcomposer::theory
