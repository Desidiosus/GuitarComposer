// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/MidiFileImport.h"
#include "plugin/sketch/ScaleChips.h"
#include "plugin/ui/sketch/ChordRow.h"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace guitarcomposer::plugin
{

ChordRow::Hover ChordRow::dropHoverAt(const float x) const
{
    const auto [kind, index] = dropTargetAt(layout_, model_.section, x);
    if (kind == DropKind::Replace)
    {
        return {.target = {.hit = RowHit::Block, .index = index}, .offeredGap = {}, .dropping = true};
    }
    return insertHoverAt(index);
}

ChordRow::Hover ChordRow::insertHoverAt(const std::size_t index) const
{
    if (index >= layout_.blocks.size() && layout_.ghost)
    {
        return {.target = {.hit = RowHit::Ghost, .index = index}, .offeredGap = {}, .dropping = true};
    }
    return {.target = {.hit = RowHit::Gap, .index = index}, .offeredGap = index, .dropping = true};
}

std::optional<std::size_t> ChordRow::replacedSlot() const
{
    if (drag_.drop && drag_.drop->kind == DropKind::Replace)
    {
        return drag_.drop->index;
    }
    if (hover_.dropping && hover_.target.hit == RowHit::Block)
    {
        return hover_.target.index;
    }
    return std::nullopt;
}

bool ChordRow::isInterestedInDragSource(const SourceDetails& details)
{
    return details.description == kScaleChipDragDescription;
}

void ChordRow::itemDragEnter(const SourceDetails& details)
{
    setHover(dropHoverAt(static_cast<float>(details.localPosition.x)));
}

void ChordRow::itemDragMove(const SourceDetails& details)
{
    setHover(dropHoverAt(static_cast<float>(details.localPosition.x)));
    autoScrollAt(details.localPosition.toFloat());
}

void ChordRow::itemDragExit(const SourceDetails&)
{
    setHover({});
}

void ChordRow::itemDropped(const SourceDetails& details)
{
    const auto drop = dropTargetAt(layout_, model_.section, static_cast<float>(details.localPosition.x));
    setHover({});
    if (callbacks_.chipDropped)
    {
        callbacks_.chipDropped(drop);
    }
    // The keys should act on the dropped chord.
    grabKeyboardFocus();
}

bool ChordRow::isInterestedInFileDrag(const juce::StringArray& files)
{
    return firstMidiFile(files).has_value();
}

void ChordRow::fileDragMove(const juce::StringArray&, const std::int32_t x, const std::int32_t y)
{
    setHover(insertHoverAt(insertBoundaryAt(layout_, static_cast<float>(x))));
    autoScrollAt(juce::Point(x, y).toFloat());
}

void ChordRow::fileDragExit(const juce::StringArray&)
{
    setHover({});
}

void ChordRow::filesDropped(const juce::StringArray& files, const std::int32_t x, const std::int32_t)
{
    const auto boundary = insertBoundaryAt(layout_, static_cast<float>(x));
    setHover({});
    const auto midi = firstMidiFile(files);
    if (midi && callbacks_.fileDropped)
    {
        callbacks_.fileDropped(*midi, boundary);
    }
    grabKeyboardFocus();
}

} // namespace guitarcomposer::plugin
