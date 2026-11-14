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
#include <vector>

namespace guitarcomposer::sketch
{

inline constexpr std::size_t kMaxChordNotes = guitar::kMaxStrings;

struct SketchChord
{
    std::vector<std::int32_t> midiNotes{};
    std::optional<guitar::Shape> shape{};
    std::optional<theory::Chord> name{};

    bool operator==(const SketchChord&) const = default;
};

bool hasPlayableNotes(const SketchChord& chord);

std::optional<theory::Chord> shownChord(const SketchChord& chord, const std::optional<theory::Scale>& scale,
                                        const theory::Catalogue& catalogue, const theory::DisplayOptions& options);

std::optional<guitar::Shape> playableShape(const SketchChord& chord, const guitar::Tuning& tuning, std::int32_t capo);

struct FretSpot
{
    /// 0 is the thickest string.
    std::int32_t string = 0;
    /// Counted from the capo.
    std::int32_t fret = 0;
};

/// Uses the chord's saved shape while it still plays the chord's notes and fits on \p board. Otherwise it places
/// the notes again.
std::expected<guitar::Shape, guitar::NoPlacement> shownShape(const SketchChord& chord, const guitar::Profile& board);

/// Applies a fretboard click at \p spot to \p chord, which is nullopt for a rest. Clicking a note the chord plays
/// removes it, and clicking anywhere else moves that string's note there. Removing the last note returns nullopt.
/// If the chord can't be shown on \p board, it comes back unchanged.
std::optional<SketchChord> editedAt(const std::optional<SketchChord>& chord, FretSpot spot,
                                    const guitar::Profile& board, const theory::Catalogue& catalogue);

SketchChord chordFromName(const theory::Chord& chord, const theory::Catalogue& catalogue, const guitar::Setup& setup);

} // namespace guitarcomposer::sketch
