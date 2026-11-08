// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/shapes/ShapeGenerator.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/Constants.h"
#include "engine/theory/chords/Chord.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace guitarcomposer::guitar
{

inline constexpr std::int32_t kBassRegister = theory::kMiddleC - 2 * theory::kSemitonesPerOctave;
inline constexpr std::int32_t kChordRegister = theory::kMiddleC - theory::kSemitonesPerOctave;

struct VoicedChord
{
    std::vector<std::int32_t> notes;
    std::optional<Shape> shape;
};

struct VoicedChords
{
    std::vector<std::vector<std::int32_t>> notes;
    std::vector<std::size_t> unplaced;
};

std::vector<std::int32_t> blockVoicing(const theory::Chord& chord);
// Plays the chord's best shape, or a block voicing when no shape fits the profile.
VoicedChord voiceChord(const theory::Chord& chord, const theory::Catalogue& catalogue, const Setup& setup);
VoicedChords voiceChords(const std::vector<theory::Chord>& chords, const theory::Catalogue& catalogue,
                         const Setup& setup);

} // namespace guitarcomposer::guitar
