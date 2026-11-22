// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ScaleChips.h"
#include "plugin/ui/sketch/ChordRow.h"

namespace guitarcomposer::plugin
{

ChordRow::Hover ChordRow::dropHoverAt(const float x) const
{
    const auto [kind, index] = dropTargetAt(layout_, model_.section, x);
    if (kind == DropKind::Fill)
    {
        return {.target = {.hit = RowHit::Block, .index = index}, .offeredGap = {}, .dropping = true};
    }
    if (index >= layout_.blocks.size() && layout_.ghost)
    {
        return {.target = {.hit = RowHit::Ghost, .index = index}, .offeredGap = {}, .dropping = true};
    }
    return {.target = {.hit = RowHit::Gap, .index = index}, .offeredGap = index, .dropping = true};
}

bool ChordRow::isDropFillTarget(const std::size_t slot) const
{
    return hover_.dropping && hover_.target == RowTarget{.hit = RowHit::Block, .index = slot};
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

} // namespace guitarcomposer::plugin
