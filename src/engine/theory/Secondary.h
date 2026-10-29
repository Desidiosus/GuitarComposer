// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/Chord.h"
#include "engine/theory/Diatonic.h"
#include "engine/theory/Scale.h"

#include <optional>

namespace guitarcomposer::theory
{

struct TwoFive
{
    Chord preDominant;
    Chord dominant;
};

std::optional<TwoFive> secondaryTwoFive(const Scale& scale, int targetDegree, Stack preDominantStack,
                                        const Catalogue& catalogue);

} // namespace guitarcomposer::theory
