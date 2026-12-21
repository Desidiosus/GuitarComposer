// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordSelection.h"

#include <algorithm>

namespace guitarcomposer::plugin
{

void ChordSelection::select(const std::size_t index, const SelectMode mode)
{
    switch (mode)
    {
    case SelectMode::Only:
        selectOnly(index);
        return;
    case SelectMode::Toggle:
        toggle(index);
        return;
    case SelectMode::Extend:
        extendTo(index);
        return;
    }
}

void ChordSelection::selectOnly(const std::size_t index)
{
    indices_ = {index};
    anchor_ = index;
    focus_ = index;
}

void ChordSelection::toggle(const std::size_t index)
{
    if (indices_.erase(index) == 0)
    {
        indices_.insert(index);
    }
    anchor_ = index;
    focus_ = index;
}

void ChordSelection::extendTo(const std::size_t index)
{
    if (!anchor_)
    {
        selectOnly(index);
        return;
    }
    indices_.clear();
    for (std::size_t covered = std::min(*anchor_, index); covered <= std::max(*anchor_, index); ++covered)
    {
        indices_.insert(covered);
    }
    focus_ = index;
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
        indices_.insert(first + offset);
    }
    anchor_ = first;
    focus_ = first + count - 1;
}

void ChordSelection::selectAll(const std::size_t count)
{
    selectRange(0, count);
}

void ChordSelection::add(const std::span<const std::size_t> indices)
{
    if (indices.empty())
    {
        return;
    }
    indices_.insert(indices.begin(), indices.end());
    anchor_ = indices.front();
    focus_ = indices.back();
}

void ChordSelection::clear()
{
    indices_.clear();
    anchor_.reset();
    focus_.reset();
}

void ChordSelection::clampTo(const std::size_t count)
{
    indices_.erase(indices_.lower_bound(count), indices_.end());
    const std::optional<std::size_t> last = indices_.empty() ? std::nullopt : std::optional(*indices_.rbegin());
    for (auto* end : {&anchor_, &focus_})
    {
        if (end->has_value() && **end >= count)
        {
            *end = last;
        }
    }
}

bool ChordSelection::contains(const std::size_t index) const
{
    return indices_.contains(index);
}

bool ChordSelection::isInMultiSelection(const std::size_t index) const
{
    return size() > 1 && contains(index);
}

bool ChordSelection::empty() const
{
    return indices_.empty();
}

std::size_t ChordSelection::size() const
{
    return indices_.size();
}

std::vector<std::size_t> ChordSelection::indices() const
{
    return {indices_.begin(), indices_.end()};
}

std::optional<std::size_t> ChordSelection::single() const
{
    return indices_.size() == 1 ? std::optional(*indices_.begin()) : std::nullopt;
}

std::optional<std::size_t> ChordSelection::focus() const
{
    return focus_;
}

std::optional<std::size_t> nearestSlotWithChord(const std::span<const progression::ChordSlot> slots,
                                                const std::size_t slot, const bool towardsEnd)
{
    auto next = slot;
    while (towardsEnd ? next + 1 < slots.size() : next > 0)
    {
        next = towardsEnd ? next + 1 : next - 1;
        if (slots[next].chord)
        {
            return next;
        }
    }
    return std::nullopt;
}

} // namespace guitarcomposer::plugin
