// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/ChordLibrary.h"
#include "engine/guitar/ChordShapes.h"
#include "engine/guitar/instrument/Profile.h"
#include "engine/guitar/shapes/Shape.h"
#include "engine/guitar/shapes/ShapeLibrary.h"
#include "engine/progression/Chord.h"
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

class EditedChordShapes
{
  public:
    /// Returns the request for a new list when the chord needs one.
    std::optional<ShapeListRequest> setChord(ShapeListRequest wantedRequest, bool hasPendingEdit);
    /// A list for a chord that is no longer edited is ignored.
    void setList(ShapeList list);
    /// Null while the chord's list is being made.
    [[nodiscard]] const ShapeList* list() const;
    /// Also keeps the chord's current and original shape. Call it only when the chord has a list.
    [[nodiscard]] ShapeList listForKnownShapesOnly(const guitar::KnownShapes& known) const;
    [[nodiscard]] const std::optional<guitar::Shape>& originalShape() const;

  private:
    [[nodiscard]] bool listStartsWithReplacedShape(const ShapeListRequest& wantedRequest) const;

    std::optional<ShapeListRequest> wantedRequest_;
    std::optional<guitar::Shape> originalShape_;
    std::optional<ShapeList> list_;
    bool waitingForList_ = false;
};

progression::Chord originalIfSameShape(const progression::Chord& edited, const progression::Chord& original,
                                       const guitar::Profile& fretboard);

std::string shapeCountText(std::optional<std::size_t> index, std::size_t count);

/// The chord named after the bass of \p shape, when that bass is another note of \p chord.
std::optional<theory::Chord> inversionOf(const theory::Chord& chord, const guitar::Shape& shape,
                                         const guitar::Profile& fretboard);

} // namespace guitarcomposer::plugin
