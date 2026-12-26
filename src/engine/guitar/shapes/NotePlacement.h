// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/guitar/shapes/Shape.h"

#include <cstdint>
#include <expected>
#include <functional>
#include <optional>
#include <span>
#include <vector>

namespace guitarcomposer::guitar
{

enum class PlacementProblem : std::uint8_t
{
    TooManyNotes,
    TooLow,
    TooHigh,
    SameString
};

/// The smallest group of notes that can be played on fewer strings than there are notes. A note that falls between two
/// strings' ranges is a group of one.
struct StringConflict
{
    /// Lowest first.
    std::vector<std::int32_t> notes;
    /// Thickest first.
    std::vector<std::int32_t> strings;

    bool operator==(const StringConflict&) const = default;
};

struct NoPlacement
{
    PlacementProblem problem = PlacementProblem::TooManyNotes;
    /// The note that can't be played. For PlacementProblem::TooLow it's the lowest such note, and for
    /// PlacementProblem::TooHigh the highest. Otherwise 0.
    std::int32_t outOfRangeNote = 0;
    /// Set for PlacementProblem::SameString only.
    StringConflict conflict;

    bool operator==(const NoPlacement&) const = default;
};

/// Frets count from the capo. When nothing fits within Profile::maxSpan, returns the narrowest placement found.
std::expected<Shape, NoPlacement> placeNotes(std::span<const std::int32_t> midiNotes, const Profile& profile);
std::optional<Shape> bestAllowedPlacement(std::span<const std::int32_t> midiNotes, const Profile& profile,
                                          const std::function<bool(const Shape&)>& isAllowed);

} // namespace guitarcomposer::guitar
