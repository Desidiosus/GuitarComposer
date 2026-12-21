// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/chords/Chord.h"
#include "engine/theory/harmony/Diatonic.h"
#include "engine/theory/scales/Scale.h"

#include <cstdint>
#include <optional>

namespace guitarcomposer::theory
{

struct TwoFive
{
    Chord subdominant;
    Chord dominant;
};

std::optional<TwoFive> secondaryTwoFive(const Scale& scale, std::int32_t targetDegree,
                                        DiatonicChordType subdominantChordType, const Catalogue& catalogue);

} // namespace guitarcomposer::theory
