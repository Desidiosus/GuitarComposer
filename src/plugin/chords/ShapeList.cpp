// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ShapeList.h"

#include <algorithm>
#include <iterator>
#include <string>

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

std::string shapeCountText(const std::optional<std::size_t> index, const std::size_t count)
{
    if (!index)
    {
        return std::to_string(count) + (count == 1 ? " shape" : " shapes");
    }
    return std::to_string(*index + 1) + " of " + std::to_string(count);
}

} // namespace guitarcomposer::plugin
