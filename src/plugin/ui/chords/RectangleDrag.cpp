// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/RectangleDrag.h"

#include "plugin/ui/Theme.h"
#include "plugin/ui/chords/ChordRowHint.h"
#include "plugin/ui/chords/SelectModifiers.h"

#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kRectangleDragHint = "Hold Ctrl or Shift when you start dragging to keep the chords already selected.";

juce::Rectangle<std::int32_t> rectangleIncluding(const juce::Point<std::int32_t> first,
                                                 const juce::Point<std::int32_t> second)
{
    return juce::Rectangle(first, second).withTrimmedRight(-1).withTrimmedBottom(-1);
}

} // namespace

void RectangleDrag::resizeWithAutoScroll(const juce::Component& content, const juce::MouseEvent& event,
                                         const std::int32_t edgeSize)
{
    const auto screenPosition = event.getScreenPosition();
    autoScrollParentViewport(content, event.position, edgeSize);
    rectangle = rectangleIncluding(start, content.getLocalPoint(nullptr, screenPosition));
}

ChordSelection RectangleDrag::selectionWithTouched(const std::span<const juce::Rectangle<std::int32_t>> areas) const
{
    std::vector<std::size_t> touched;
    for (std::size_t index = 0; index < areas.size(); ++index)
    {
        if (rectangle && areas[index].intersects(*rectangle))
        {
            touched.push_back(index);
        }
    }
    auto selection = addsToSelection ? selectionBefore : ChordSelection{};
    selection.add(touched);
    return selection;
}

RectangleDrag startRectangleDrag(const juce::MouseEvent& event, const ChordSelection& selection)
{
    return {.start = event.getPosition(),
            .selectionBefore = selection,
            .addsToSelection = selectModeOf(event.mods) != SelectMode::Only};
}

Hint rectangleDragHint(const std::size_t selectedCount)
{
    return {.label = selectedCountLabel(selectedCount), .text = kRectangleDragHint};
}

} // namespace guitarcomposer::plugin
