// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ShapeList.h"

#include <algorithm>
#include <iterator>
#include <string>
#include <utility>

namespace guitarcomposer::plugin
{

bool ShapeList::covers(const ShapeListRequest& wantedRequest) const
{
    return wantedRequest.slotIndex == request.slotIndex && wantedRequest.context == request.context &&
           wantedRequest.chord.withoutInversion() == request.chord.withoutInversion() &&
           (!wantedRequest.currentShape || indexOf(wantedRequest.currentShape));
}

std::optional<std::size_t> ShapeList::indexOf(const std::optional<guitar::Shape>& shape) const
{
    const auto found = std::ranges::find(shapes, shape, &guitar::ChordShape::shape);
    if (found == shapes.end())
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(std::distance(shapes.begin(), found));
}

std::optional<ShapeListRequest> EditedChordShapes::setChord(ShapeListRequest wantedRequest, const bool hasPendingEdit)
{
    if (!hasPendingEdit)
    {
        if (listStartsWithReplacedShape(wantedRequest))
        {
            list_.reset();
        }
        originalShape_ = wantedRequest.currentShape;
    }
    const bool alreadyRequested = waitingForList_ && wantedRequest == wantedRequest_;
    wantedRequest_ = std::move(wantedRequest);
    waitingForList_ = !list_ || !list_->covers(*wantedRequest_);
    return waitingForList_ && !alreadyRequested ? wantedRequest_ : std::nullopt;
}

// Keeping or cancelling a pending shape doesn't replace the chord.
bool EditedChordShapes::listStartsWithReplacedShape(const ShapeListRequest& wantedRequest) const
{
    if (!list_ || list_->shapes.empty() || list_->shapes.front().group != guitar::ShapeGroup::Current)
    {
        return false;
    }
    return wantedRequest.slotIndex == wantedRequest_->slotIndex &&
           wantedRequest.currentShape != list_->shapes.front().shape &&
           wantedRequest.currentShape != wantedRequest_->currentShape && wantedRequest.currentShape != originalShape_;
}

void EditedChordShapes::setList(ShapeList list)
{
    if (waitingForList_ && list.request == wantedRequest_)
    {
        list_ = std::move(list);
        waitingForList_ = false;
    }
}

const ShapeList* EditedChordShapes::list() const
{
    return list_ && !waitingForList_ ? &*list_ : nullptr;
}

ShapeList EditedChordShapes::listForKnownShapesOnly(const guitar::KnownShapes& known) const
{
    auto list = *list_;
    std::erase_if(list.shapes,
                  [&](const guitar::ChordShape& listed)
                  {
                      const auto id = guitar::ShapeId::of(listed.shape, list.request.context.profile.tuning);
                      const bool isKept = known.contains(id) || listed.shape == wantedRequest_->currentShape ||
                                          listed.shape == originalShape_;
                      return !isKept;
                  });
    return list;
}

const std::optional<guitar::Shape>& EditedChordShapes::originalShape() const
{
    return originalShape_;
}

// The original can have another name or no saved shape, so all of it comes back with its shape.
progression::Chord originalIfSameShape(const progression::Chord& edited, const progression::Chord& original,
                                       const guitar::Profile& fretboard)
{
    const auto originalShape = progression::displayedShape(original, fretboard);
    return originalShape && edited.shape == *originalShape ? original : edited;
}

std::string shapeCountText(const std::optional<std::size_t> index, const std::size_t count)
{
    if (!index)
    {
        return std::to_string(count) + (count == 1 ? " shape" : " shapes");
    }
    return std::to_string(*index + 1) + " of " + std::to_string(count);
}

std::optional<theory::Chord> inversionOf(const theory::Chord& chord, const guitar::Shape& shape,
                                         const guitar::Profile& fretboard)
{
    auto named = progression::withShape(chord, shape, fretboard).name;
    if (!named || *named == chord.withoutInversion())
    {
        return std::nullopt;
    }
    return named;
}

} // namespace guitarcomposer::plugin
