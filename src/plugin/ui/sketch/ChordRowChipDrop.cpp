// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ScaleChips.h"
#include "plugin/ui/sketch/ChordRow.h"

namespace guitarcomposer::plugin
{

bool ChordRow::isChipFillTarget(const std::size_t slot) const
{
    return chipDrop_ && chipDrop_->kind == DropKind::Fill && chipDrop_->index == slot;
}

bool ChordRow::isInterestedInDragSource(const SourceDetails& details)
{
    return details.description == kScaleChipDragDescription;
}

void ChordRow::itemDragEnter(const SourceDetails& details)
{
    showChipDrop(static_cast<float>(details.localPosition.x));
}

void ChordRow::itemDragMove(const SourceDetails& details)
{
    showChipDrop(static_cast<float>(details.localPosition.x));
    autoScrollAt(details.localPosition.toFloat());
}

void ChordRow::itemDragExit(const SourceDetails&)
{
    clearChipDrop();
}

void ChordRow::itemDropped(const SourceDetails& details)
{
    const auto drop = dropTargetAt(layout_, model_.section, static_cast<float>(details.localPosition.x));
    clearChipDrop();
    if (callbacks_.chipDropped)
    {
        callbacks_.chipDropped(drop);
    }
    // The keys should act on the dropped chord.
    grabKeyboardFocus();
}

void ChordRow::showChipDrop(const float x)
{
    const auto drop = dropTargetAt(layout_, model_.section, x);
    if (drop == chipDrop_)
    {
        return;
    }
    chipDrop_ = drop;
    setHover({});
    repaint();
}

void ChordRow::clearChipDrop()
{
    chipDrop_.reset();
    repaint();
}

bool ChordRow::isChipInsertAtEnd() const
{
    return chipDrop_ && chipDrop_->kind == DropKind::Insert && chipDrop_->index >= layout_.blocks.size();
}

} // namespace guitarcomposer::plugin
