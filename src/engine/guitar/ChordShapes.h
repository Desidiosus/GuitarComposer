// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/ChordLibrary.h"
#include "engine/guitar/shapes/Fingering.h"
#include "engine/guitar/shapes/Shape.h"
#include "engine/theory/chords/Chord.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace guitarcomposer::guitar
{

inline constexpr std::size_t kMaxChordShapes = 24;

enum class ShapeGroup : std::uint8_t
{
    Current,
    Common,
    StandardBarre,
    OtherLibrary,
    Generated
};

enum class LibraryNearCopies : std::uint8_t
{
    Exclude,
    Include
};

struct ChordShape
{
    Shape shape;
    Fingering fingering;
    ShapeGroup group = ShapeGroup::Generated;

    bool operator==(const ChordShape&) const = default;
};

/// An inversion gets the same list as its root position.
/// \p currentShape is put first when the list doesn't hold it.
std::vector<ChordShape> chordShapes(const theory::Chord& chord, const std::optional<Shape>& currentShape,
                                    std::span<const LibraryEntry> entries, const LibraryContext& context,
                                    LibraryNearCopies nearCopies = LibraryNearCopies::Exclude);

} // namespace guitarcomposer::guitar
