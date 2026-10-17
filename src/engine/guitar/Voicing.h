// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/ShapeGenerator.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/Chord.h"
#include "engine/theory/Constants.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace guitarcomposer::guitar
{

inline constexpr int kBassRegister = theory::kMiddleC - 2 * theory::kSemitonesPerOctave;
inline constexpr int kChordRegister = theory::kMiddleC - theory::kSemitonesPerOctave;

struct VoicedChord
{
    std::vector<int> notes;
    std::optional<Shape> shape;
};

struct VoicedChords
{
    std::vector<std::vector<int>> notes;
    std::vector<std::size_t> unplaced;
};

std::vector<int> blockVoicing(const theory::Chord& chord);
// Plays the chord's best shape, or a block voicing when no shape fits the profile.
VoicedChord voiceChord(const theory::Chord& chord, const theory::Catalogue& catalogue, const Setup& setup);
VoicedChords voiceChords(const std::vector<theory::Chord>& chords, const theory::Catalogue& catalogue,
                         const Setup& setup);

} // namespace guitarcomposer::guitar
