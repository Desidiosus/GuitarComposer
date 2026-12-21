// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/guitar/instrument/Tuning.h"
#include "engine/guitar/shapes/NotePlacement.h"
#include "engine/guitar/shapes/Shape.h"
#include "engine/guitar/shapes/ShapeGenerator.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/chords/Chord.h"
#include "engine/theory/scales/Scale.h"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

namespace guitarcomposer::progression
{

inline constexpr std::size_t kMaxChordNotes = guitar::kMaxStrings;

struct Chord
{
    std::vector<std::int32_t> midiNotes{};
    std::optional<guitar::Shape> shape{};
    std::optional<theory::Chord> name{};

    bool operator==(const Chord&) const = default;
};

bool hasPlayableNotes(const Chord& chord);

std::optional<theory::Chord> displayedName(const Chord& chord, const std::optional<theory::Scale>& scale,
                                           const theory::Catalogue& catalogue, const theory::DisplayOptions& options);

std::optional<guitar::Shape> playableShape(const Chord& chord, const guitar::Tuning& tuning, std::int32_t capo);

struct FretPosition
{
    /// 0 is the thickest string.
    std::int32_t string = 0;
    /// Counted from the capo.
    std::int32_t fret = 0;
};

/// Prefers the chord's saved shape while it still plays the notes and fits on \p fretboard.
std::expected<guitar::Shape, guitar::NoPlacement> displayedShape(const Chord& chord, const guitar::Profile& fretboard);

/// \p chord and the result are nullopt for a rest. A chord with no shape on \p fretboard comes back unchanged.
std::optional<Chord> editedAt(const std::optional<Chord>& chord, FretPosition position,
                              const guitar::Profile& fretboard, const theory::Catalogue& catalogue);

/// The name follows the bass of \p shape, so C becomes C/E with E in the bass.
Chord withShape(const theory::Chord& chord, const guitar::Shape& shape, const guitar::Profile& fretboard);

Chord chordFromName(const theory::Chord& chord, const theory::Catalogue& catalogue, const guitar::VoicingSetup& setup);
Chord chordFromPlayed(const theory::Chord& chord, std::span<const std::int32_t> played,
                      const theory::Catalogue& catalogue, const guitar::VoicingSetup& setup);
Chord guitarChordFromPlayed(const theory::Chord& chord, std::span<const std::int32_t> played,
                            const theory::Catalogue& catalogue, const guitar::VoicingSetup& setup);

} // namespace guitarcomposer::progression
