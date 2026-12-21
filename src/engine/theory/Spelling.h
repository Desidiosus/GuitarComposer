// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/chords/Chord.h"
#include "engine/theory/pitch/Interval.h"
#include "engine/theory/pitch/Note.h"
#include "engine/theory/scales/Scale.h"

#include <cstdint>
#include <optional>

namespace guitarcomposer::theory
{

enum class SpellingPolicy : std::uint8_t
{
    ScaleAware,
    Sharps,
    Flats
};

struct SpellingContext
{
    std::optional<Scale> key;
};

Note tonicSpelling(std::int32_t pitchClass, const ScaleType& type);
Note spell(std::int32_t pitchClass, const SpellingContext& context, SpellingPolicy policy = SpellingPolicy::ScaleAware);
Note withoutDoubleAccidental(Note note, const SpellingContext& context);
Note bassNote(const Chord& chord, std::int32_t bassPitchClass, const SpellingContext& context);
Chord withBassPitchClass(const Chord& chord, std::int32_t bassPitchClass);
Chord spelledChord(const Chord& chord, const SpellingContext& context);
Chord spelledInKey(const Chord& chord, const SpellingContext& context);

} // namespace guitarcomposer::theory
