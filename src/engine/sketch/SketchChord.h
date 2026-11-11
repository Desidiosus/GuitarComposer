// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Tuning.h"
#include "engine/guitar/shapes/Shape.h"
#include "engine/guitar/shapes/ShapeGenerator.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/chords/Chord.h"
#include "engine/theory/scales/Scale.h"

#include <cstddef>
#include <cstdint>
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

SketchChord chordFromName(const theory::Chord& chord, const theory::Catalogue& catalogue, const guitar::Setup& setup);

} // namespace guitarcomposer::sketch
