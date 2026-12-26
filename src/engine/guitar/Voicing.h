// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/shapes/ShapeGenerator.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/Constants.h"
#include "engine/theory/chords/Chord.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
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
    std::vector<std::size_t> unvoiced;
};

std::vector<std::int32_t> blockVoicing(const theory::Chord& chord);
VoicedChord voiceChord(const theory::Chord& chord, const theory::Catalogue& catalogue, const VoicingSetup& setup);
std::optional<Shape> placeNotesForOneHand(std::span<const std::int32_t> midiNotes, const VoicingSetup& setup);
/// The earliest of the closest candidates wins, so pass them in ranking order. Needs at least one candidate.
std::size_t closestCandidate(std::span<const std::vector<std::int32_t>> candidates,
                             std::span<const std::int32_t> played);
/// \p played must not be empty.
std::optional<VoicedChord> closestVoicing(const theory::Chord& chord, std::span<const std::int32_t> played,
                                          const theory::Catalogue& catalogue, const VoicingSetup& setup);
VoicedChords voiceChords(const std::vector<theory::Chord>& chords, const theory::Catalogue& catalogue,
                         const VoicingSetup& setup);

} // namespace guitarcomposer::guitar
