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

/// Frets count from the capo. When nothing fits within Profile::maxSpan, returns the narrowest placement found.
std::expected<Shape, NoPlacement> placeNotes(std::span<const std::int32_t> midiNotes, const Profile& profile);

} // namespace guitarcomposer::guitar
