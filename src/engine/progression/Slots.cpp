// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/Slots.h"

#include "engine/progression/SlotsDetail.h"
#include "engine/theory/time/Beats.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ranges>
#include <span>
#include <utility>

namespace guitarcomposer::progression
{

namespace
{

enum class SectionSegment : std::uint8_t
{
    BeforeRepeat,
    RepeatBody,
    FirstEnding,
    AfterRepeat
};

SectionSegment segmentOf(const Repeat& repeat, const std::size_t index)
{
    if (index < repeat.startSlot)
    {
        return SectionSegment::BeforeRepeat;
    }
    if (index < repeat.bodyEnd())
    {
        return SectionSegment::RepeatBody;
    }
    return index < repeat.end() ? SectionSegment::FirstEnding : SectionSegment::AfterRepeat;
}

SectionSegment segmentForInsert(const Repeat& repeat, const std::size_t index, const SegmentSource segmentSource)
{
    if (segmentSource == SegmentSource::NextSlot)
    {
        return segmentOf(repeat, index);
    }
    if (index == 0)
    {
        return SectionSegment::BeforeRepeat;
    }
    return segmentOf(repeat, index - 1);
}

std::size_t* slotCountOf(Repeat& repeat, const SectionSegment sectionSegment)
{
    switch (sectionSegment)
    {
    case SectionSegment::BeforeRepeat:
        return &repeat.startSlot;
    case SectionSegment::RepeatBody:
        return &repeat.bodySlotCount;
    case SectionSegment::FirstEnding:
        return &repeat.firstEndingSlotCount;
    case SectionSegment::AfterRepeat:
        return nullptr;
    }
    std::unreachable();
}

} // namespace

namespace detail
{

bool insertSlotsUnchecked(session::Section& section, const InsertPoint target, const std::span<const ChordSlot> slots)
{
    const auto [index, segmentSource] = target;
    if (index > section.slots.size())
    {
        return false;
    }
    if (section.repeat)
    {
        if (auto* const count = slotCountOf(*section.repeat, segmentForInsert(*section.repeat, index, segmentSource)))
        {
            *count += slots.size();
        }
    }
    section.slots.insert(section.slots.begin() + static_cast<std::ptrdiff_t>(index), slots.begin(), slots.end());
    return true;
}

bool canLengthenBy(const session::Section& section, const double beats, const theory::Meter& songMeter)
{
    return beats < beatsLeft(section, songMeter) + theory::kBeatTolerance;
}

} // namespace detail

namespace
{

bool hasOneSlot(const Repeat& repeat, const SectionSegment sectionSegment)
{
    return (sectionSegment == SectionSegment::RepeatBody && repeat.bodySlotCount == 1) ||
           (sectionSegment == SectionSegment::FirstEnding && repeat.firstEndingSlotCount == 1);
}

void removeSlot(session::Section& section, const std::size_t index)
{
    if (removingLeavesRest(section, index))
    {
        section.slots[index].chord.reset();
        return;
    }
    if (section.repeat)
    {
        auto& repeat = *section.repeat;
        if (auto* const count = slotCountOf(repeat, segmentOf(repeat, index)))
        {
            --*count;
        }
        if (repeat.bodySlotCount == 0)
        {
            section.repeat.reset();
        }
    }
    section.slots.erase(section.slots.begin() + static_cast<std::ptrdiff_t>(index));
}

} // namespace

bool removingLeavesRest(const session::Section& section, const std::size_t index)
{
    if (!hasEndings(section) || !section.slots[index].chord)
    {
        return false;
    }
    return hasOneSlot(*section.repeat, segmentOf(*section.repeat, index));
}

double barLengthInBeatsAt(const session::Section& section, const std::size_t index, const theory::Meter& songMeter)
{
    const auto meter = session::sectionMeter(section, songMeter);
    return theory::barLengthInBeats(theory::signatureAt(meter, section.startBeatsOf(index)));
}

bool isValidSlotLength(const double lengthBeats)
{
    return lengthBeats > 0.0 && lengthBeats <= kMaxSlotBeats;
}

double maxLengthInBeats(const session::Section& section, const theory::Meter& songMeter)
{
    return theory::barStartBeats(session::sectionMeter(section, songMeter), kMaxBarsPerSection + 1);
}

double beatsLeft(const session::Section& section, const theory::Meter& songMeter)
{
    const double left = maxLengthInBeats(section, songMeter) - section.lengthBeats();
    return left < theory::kBeatTolerance ? 0.0 : left;
}

bool isFull(const session::Section& section, const theory::Meter& songMeter)
{
    return beatsLeft(section, songMeter) <= 0.0;
}

bool isPastMaxLength(const session::Section& section, const theory::Meter& songMeter)
{
    return section.lengthBeats() > maxLengthInBeats(section, songMeter) + theory::kBeatTolerance;
}

std::size_t slotCountWithin(const std::span<const ChordSlot> slots, const double maxBeats)
{
    std::size_t count = 0;
    double totalBeats = 0.0;
    for (const auto& slot : slots)
    {
        totalBeats += slot.lengthBeats;
        if (totalBeats > maxBeats + theory::kBeatTolerance)
        {
            break;
        }
        ++count;
    }
    return count;
}

bool isRestAt(const session::Section& section, const std::size_t index)
{
    return index < section.slots.size() && !section.slots[index].chord;
}

std::size_t insertSlots(session::Section& section, const std::size_t index, const std::span<const ChordSlot> slots,
                        const theory::Meter& songMeter, const SegmentSource segmentSource)
{
    const std::size_t count = slotCountWithin(slots, beatsLeft(section, songMeter));
    const InsertPoint target{.index = index, .segmentSource = segmentSource};
    return detail::insertSlotsUnchecked(section, target, slots.first(count)) ? count : 0;
}

namespace detail
{

std::vector<std::size_t> indicesInRange(const session::Section& section, const std::span<const std::size_t> indices)
{
    return {indices.begin(),
            std::ranges::find_if(indices, [&](const std::size_t index) { return index >= section.slots.size(); })};
}

std::vector<std::size_t> removeSlots(session::Section& section, const std::span<const std::size_t> indices)
{
    std::vector<std::size_t> erased;
    for (const auto index : indicesInRange(section, indices) | std::views::reverse)
    {
        if (!removingLeavesRest(section, index))
        {
            erased.insert(erased.begin(), index);
        }
        removeSlot(section, index);
    }
    return erased;
}

} // namespace detail

namespace
{

bool staysInSameSegment(const session::Section& section, const std::span<const std::size_t> moved,
                        const InsertPoint target)
{
    if (!section.repeat)
    {
        return true;
    }
    const auto& repeat = *section.repeat;
    const auto targetSegment = segmentForInsert(repeat, target.index, target.segmentSource);
    return std::ranges::all_of(moved,
                               [&](const std::size_t index) { return segmentOf(repeat, index) == targetSegment; });
}

bool includesWholeBodyOrFirstEnding(const session::Section& section, const std::span<const std::size_t> moved)
{
    if (!section.repeat)
    {
        return false;
    }
    const auto& repeat = *section.repeat;
    const auto includesSlots = [&](const std::size_t first, const std::size_t end)
    { return std::ranges::includes(moved, std::views::iota(first, end)); };
    return includesSlots(repeat.startSlot, repeat.bodyEnd()) ||
           (repeat.hasEndings() && includesSlots(repeat.bodyEnd(), repeat.end()));
}

} // namespace

namespace detail
{

std::size_t indexAfterErasing(const std::size_t index, const std::span<const std::size_t> erased)
{
    return index - static_cast<std::size_t>(std::ranges::lower_bound(erased, index) - erased.begin());
}

bool moveLeavesSlotsInPlace(const session::Section& section, const std::span<const std::size_t> moved,
                            const InsertPoint target)
{
    const bool contiguous = moved.back() - moved.front() + 1 == moved.size();
    const bool insertsWithinOrBeside = moved.front() <= target.index && target.index <= moved.back() + 1;
    return contiguous && insertsWithinOrBeside &&
           (staysInSameSegment(section, moved, target) || includesWholeBodyOrFirstEnding(section, moved));
}

InsertPoint insertPointAfterRemoving(const session::Section& section, const session::Section& sectionWithoutMovedSlots,
                                     const std::span<const std::size_t> erased, const InsertPoint target)
{
    auto point = target;
    point.index = indexAfterErasing(target.index, erased);
    if (!section.repeat || !sectionWithoutMovedSlots.repeat)
    {
        return point;
    }
    const auto wanted = segmentForInsert(*section.repeat, target.index, target.segmentSource);
    if (segmentForInsert(*sectionWithoutMovedSlots.repeat, point.index, point.segmentSource) == wanted)
    {
        return point;
    }
    const auto other =
        point.segmentSource == SegmentSource::NextSlot ? SegmentSource::PreviousSlot : SegmentSource::NextSlot;
    if (segmentForInsert(*sectionWithoutMovedSlots.repeat, point.index, other) == wanted)
    {
        point.segmentSource = other;
    }
    return point;
}

} // namespace detail

std::vector<ChordSlot> slotsAt(const session::Section& section, const std::span<const std::size_t> indices)
{
    return detail::indicesInRange(section, indices) |
           std::views::transform([&](const std::size_t index) { return section.slots[index]; }) |
           std::ranges::to<std::vector>();
}

namespace
{

InsertPoint pastePoint(const session::Section& section, const std::optional<std::size_t> lastSelected)
{
    if (!lastSelected)
    {
        return {.index = section.slots.size()};
    }
    return {.index = *lastSelected + 1, .segmentSource = SegmentSource::PreviousSlot};
}

} // namespace

SlotRange pasteSlots(session::Section& section, const std::optional<std::size_t> lastSelected,
                     const std::span<const ChordSlot> slots, const theory::Meter& songMeter)
{
    const auto [index, segmentSource] = pastePoint(section, lastSelected);
    return {.first = index, .count = insertSlots(section, index, slots, songMeter, segmentSource)};
}

void resizeSlots(session::Section& section, const std::span<const std::size_t> indices, const std::size_t draggedIndex,
                 const double endBeats, const double gridStepBeats, const theory::Meter& songMeter)
{
    const auto resized = detail::indicesInRange(section, indices);
    if (resized.empty() || draggedIndex >= section.slots.size())
    {
        return;
    }
    if (!std::isfinite(endBeats) || !std::isfinite(gridStepBeats) || gridStepBeats <= 0.0)
    {
        return;
    }
    const auto [shortestSlotBeats, longestSlotBeats] = std::ranges::minmax(
        resized | std::views::transform([&](const std::size_t index) { return section.slots[index].lengthBeats; }));
    const double currentEnd = section.startBeatsOf(draggedIndex + 1);
    const double maxAddedBeatsPerSlot =
        std::min(kMaxSlotBeats - longestSlotBeats, beatsLeft(section, songMeter) / static_cast<double>(resized.size()));
    const double earliestEnd =
        std::min(theory::firstGridLineFrom(currentEnd + gridStepBeats - shortestSlotBeats, gridStepBeats), currentEnd);
    const double latestEnd =
        std::max(theory::lastGridLineUpTo(currentEnd + maxAddedBeatsPerSlot, gridStepBeats), currentEnd);
    const double newEnd = std::clamp(theory::nearestGridLine(endBeats, gridStepBeats), earliestEnd, latestEnd);
    for (const auto index : resized)
    {
        section.slots[index].lengthBeats += newEnd - currentEnd;
    }
}

void moveSlotStart(session::Section& section, const std::size_t index, const double startBeats,
                   const double gridStepBeats)
{
    if (index == 0 || index >= section.slots.size())
    {
        return;
    }
    if (!std::isfinite(startBeats) || !std::isfinite(gridStepBeats) || gridStepBeats <= 0.0)
    {
        return;
    }
    const double previousStart = section.startBeatsOf(index - 1);
    const double currentStart = section.startBeatsOf(index);
    const double endBeats = section.startBeatsOf(index + 1);
    const double earliestStart = std::max(theory::firstGridLineFrom(previousStart + gridStepBeats, gridStepBeats),
                                          theory::firstGridLineFrom(endBeats - kMaxSlotBeats, gridStepBeats));
    const double latestStart = std::min(theory::lastGridLineUpTo(endBeats - gridStepBeats, gridStepBeats),
                                        theory::lastGridLineUpTo(previousStart + kMaxSlotBeats, gridStepBeats));
    const double newStart = std::clamp(theory::nearestGridLine(startBeats, gridStepBeats),
                                       std::min(earliestStart, currentStart), std::max(latestStart, currentStart));
    section.slots[index - 1].lengthBeats += newStart - currentStart;
    section.slots[index].lengthBeats -= newStart - currentStart;
}

} // namespace guitarcomposer::progression
