// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/chords/Chord.h"
#include "engine/theory/scales/Scale.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace guitarcomposer::theory
{

enum class DiatonicChordType : std::uint8_t
{
    Triads,
    Sevenths,
    Ninths,
    Elevenths,
    Thirteenths,
    Sus2,
    Sus4
};

struct DiatonicChord
{
    std::int32_t degree = 0;
    Chord chord;
};

std::vector<DiatonicChord> diatonicChords(const Scale& scale, DiatonicChordType chordType);
std::optional<Chord> diatonicChord(const Scale& scale, std::int32_t degree, DiatonicChordType chordType);
std::vector<const ChordQuality*> qualitiesFitting(const Scale& scale, std::int32_t degree, const Catalogue& catalogue);

/// A scale with fewer than seven notes gives the major or natural minor scale that holds it.
Scale parentScaleOf(const Scale& scale, const Catalogue& catalogue);

} // namespace guitarcomposer::theory
