// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/DisplayOptions.h"
#include "engine/theory/chords/Chord.h"
#include "engine/theory/pitch/Interval.h"
#include "engine/theory/pitch/Note.h"
#include "engine/theory/scales/Scale.h"

#include <cstdint>
#include <optional>

namespace guitarcomposer::theory
{

struct SpellingContext
{
    std::optional<Scale> key;
};

Note tonicSpelling(std::int32_t pitchClass, const ScaleType& type);
Note spell(std::int32_t pitchClass, const SpellingContext& context, SpellingPolicy policy = SpellingPolicy::ScaleAware);
Note withoutDoubleAccidental(Note note, const SpellingContext& context, SpellingPolicy policy);
Note spellBass(const Chord& chord, std::int32_t bassPitchClass, const SpellingContext& context, SpellingPolicy policy);
Chord spelledChord(const Chord& chord, const SpellingContext& context, SpellingPolicy policy);
Chord respell(const Chord& chord, const SpellingContext& context, SpellingPolicy policy = SpellingPolicy::ScaleAware);

} // namespace guitarcomposer::theory
