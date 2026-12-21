// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/ChordLibrary.h"
#include "engine/guitar/ChordShapes.h"
#include "engine/guitar/shapes/Shape.h"
#include "engine/theory/chords/Chord.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

struct ShapeListRequest
{
    std::size_t slotIndex;
    theory::Chord chord;
    std::optional<guitar::Shape> currentShape;
    guitar::LibraryContext context;

    bool operator==(const ShapeListRequest&) const = default;
};

struct ShapeList
{
    ShapeListRequest request;
    std::vector<guitar::ChordShape> shapes;

    [[nodiscard]] bool covers(const ShapeListRequest& wantedRequest) const;
    [[nodiscard]] std::optional<std::size_t> indexOf(const std::optional<guitar::Shape>& shape) const;
};

std::string shapeCountText(std::optional<std::size_t> index, std::size_t count);

} // namespace guitarcomposer::plugin
