// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/chords/Chord.h"
#include "engine/theory/pitch/Interval.h"
#include "engine/theory/pitch/PitchClassSet.h"

#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace guitarcomposer::theory
{

struct ChordTones
{
    PitchClassSet allowed;
    PitchClassSet required;
    std::int32_t root = 0;
    std::optional<std::int32_t> bass;
    std::vector<std::pair<std::int32_t, Interval>> intervals;
};

ChordTones chordTones(const Chord& chord, const Catalogue* catalogue);

std::vector<Interval> omittedIntervals(const ChordTones& tones, PitchClassSet sounding);

bool agreesWithNotes(const Chord& chord, std::span<const std::int32_t> midiNotes, const Catalogue& catalogue);

} // namespace guitarcomposer::theory
