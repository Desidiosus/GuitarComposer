// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/Chord.h"
#include "engine/theory/Scale.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace guitarcomposer::theory
{

enum class Stack : std::uint8_t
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
    int degree = 0;
    Chord chord;
};

std::vector<DiatonicChord> diatonicChords(const Scale& scale, Stack stack);
std::optional<Chord> diatonicChord(const Scale& scale, int degree, Stack stack);
std::vector<const ChordQuality*> qualitiesFitting(const Scale& scale, int degree, const Catalogue& catalogue);

} // namespace guitarcomposer::theory
