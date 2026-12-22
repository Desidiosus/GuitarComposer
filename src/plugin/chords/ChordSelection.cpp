// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordSelection.h"

#include <algorithm>

namespace guitarcomposer::plugin
{

void ChordSelection::select(const std::size_t slot, const SelectMode mode)
{
    switch (mode)
    {
    case SelectMode::Only:
        selectOnly(slot);
        return;
    case SelectMode::Toggle:
        toggle(slot);
        return;
    case SelectMode::Extend:
        extendTo(slot);
        return;
    }
}

void ChordSelection::selectOnly(const std::size_t slot)
{
    slots_ = {slot};
    anchor_ = slot;
    focus_ = slot;
}

void ChordSelection::toggle(const std::size_t slot)
{
    if (slots_.erase(slot) == 0)
    {
        slots_.insert(slot);
    }
    anchor_ = slot;
    focus_ = slot;
}

void ChordSelection::extendTo(const std::size_t slot)
{
    if (!anchor_)
    {
        selectOnly(slot);
        return;
    }
    slots_.clear();
    for (std::size_t covered = std::min(*anchor_, slot); covered <= std::max(*anchor_, slot); ++covered)
    {
        slots_.insert(covered);
    }
    focus_ = slot;
}

void ChordSelection::selectRange(const std::size_t first, const std::size_t count)
{
    clear();
    if (count == 0)
    {
        return;
    }
    for (std::size_t offset = 0; offset < count; ++offset)
    {
        slots_.insert(first + offset);
    }
    anchor_ = first;
    focus_ = first + count - 1;
}

void ChordSelection::selectAll(const std::size_t slotCount)
{
    selectRange(0, slotCount);
}

void ChordSelection::clear()
{
    slots_.clear();
    anchor_.reset();
    focus_.reset();
}

void ChordSelection::clampTo(const std::size_t slotCount)
{
    slots_.erase(slots_.lower_bound(slotCount), slots_.end());
    const std::optional<std::size_t> last = slots_.empty() ? std::nullopt : std::optional(*slots_.rbegin());
    for (auto* end : {&anchor_, &focus_})
    {
        if (end->has_value() && **end >= slotCount)
        {
            *end = last;
        }
    }
}

bool ChordSelection::contains(const std::size_t slot) const
{
    return slots_.contains(slot);
}

bool ChordSelection::isInMultiSelection(const std::size_t slot) const
{
    return size() > 1 && contains(slot);
}

bool ChordSelection::empty() const
{
    return slots_.empty();
}

std::size_t ChordSelection::size() const
{
    return slots_.size();
}

std::vector<std::size_t> ChordSelection::indices() const
{
    return {slots_.begin(), slots_.end()};
}

std::optional<std::size_t> ChordSelection::single() const
{
    return slots_.size() == 1 ? std::optional(*slots_.begin()) : std::nullopt;
}

std::optional<std::size_t> ChordSelection::focus() const
{
    return focus_;
}

} // namespace guitarcomposer::plugin
