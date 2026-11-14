// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/guitar/shapes/Shape.h"

#include <cstdint>
#include <expected>
#include <span>

namespace guitarcomposer::guitar
{

enum class PlacementProblem : std::uint8_t
{
    TooManyNotes,
    TooLow,
    TooHigh,
    SameString
};

struct NoPlacement
{
    PlacementProblem problem = PlacementProblem::TooManyNotes;
    /// The note that can't be reached. For PlacementProblem::TooLow it's the lowest such note, and for
    /// PlacementProblem::TooHigh the highest. Otherwise 0.
    std::int32_t midi = 0;

    bool operator==(const NoPlacement&) const = default;
};

/// Puts each note on its own string, with frets counted from the capo. It prefers the lowest placement that fits
/// within Profile::maxSpan. If none fits, it returns the narrowest placement it can find.
std::expected<Shape, NoPlacement> placeNotes(std::span<const std::int32_t> midiNotes, const Profile& profile);

} // namespace guitarcomposer::guitar
