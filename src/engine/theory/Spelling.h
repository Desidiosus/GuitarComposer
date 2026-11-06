// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Chord.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/Interval.h"
#include "engine/theory/Note.h"
#include "engine/theory/Scale.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace guitarcomposer::theory
{

struct SpellingContext
{
    std::optional<Scale> key;
};

Note tonicSpelling(std::int32_t pitchClass, const ScaleType& type);
Note spell(std::int32_t pitchClass, const SpellingContext& context, SpellingPolicy policy = SpellingPolicy::ScaleAware);
Note spellBass(Note root, const std::vector<Interval>& formula, std::int32_t bassPitchClass,
               const SpellingContext& context, SpellingPolicy policy);
Chord respell(const Chord& chord, const SpellingContext& context, SpellingPolicy policy = SpellingPolicy::ScaleAware);

} // namespace guitarcomposer::theory
