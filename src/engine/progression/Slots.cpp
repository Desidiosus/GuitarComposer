// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/Slots.h"

#include "engine/theory/time/Beats.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <ranges>
#include <span>
#include <utility>
#include <variant>

namespace guitarcomposer::progression
{

namespace
{

namespace segment
{

struct BeforeRepeat
{
    bool operator==(const BeforeRepeat&) const = default;
};

struct RepeatBody
{
    bool operator==(const RepeatBody&) const = default;
};

struct RepeatEnding
{
    /// Index into Repeat::endings
    std::size_t index = 0;

    bool operator==(const RepeatEnding&) const = default;
};

struct AfterRepeat
{
    bool operator==(const AfterRepeat&) const = default;
};

} // namespace segment

using SectionSegment =
    std::variant<segment::BeforeRepeat, segment::RepeatBody, segment::RepeatEnding, segment::AfterRepeat>;

SectionSegment segmentOf(const Repeat& repeat, const std::size_t index)
{
    if (index < repeat.startSlot)
    {
        return segment::BeforeRepeat{};
    }
    if (index < repeat.bodyEnd())
    {
        return segment::RepeatBody{};
    }
    for (std::size_t ending = 0; ending < repeat.endings.size(); ++ending)
    {
        if (index < repeat.endingEnd(ending))
        {
            return segment::RepeatEnding{.index = ending};
        }
    }
    return segment::AfterRepeat{};
}

SectionSegment segmentForInsert(const Repeat& repeat, const std::size_t index, const SegmentSource segmentSource)
{
    if (segmentSource == SegmentSource::NextSlot)
    {
        return segmentOf(repeat, index);
    }
    if (index == 0)
    {
        return segment::BeforeRepeat{};
    }
    return segmentOf(repeat, index - 1);
}

std::size_t* slotCountOf(Repeat& repeat, const SectionSegment& sectionSegment)
{
    if (std::holds_alternative<segment::BeforeRepeat>(sectionSegment))
    {
        return &repeat.startSlot;
    }
    if (std::holds_alternative<segment::RepeatBody>(sectionSegment))
    {
        return &repeat.bodySlotCount;
    }
    if (const auto* const ending = std::get_if<segment::RepeatEnding>(&sectionSegment))
    {
        return &repeat.endings[ending->index].slotCount;
    }
    return nullptr;
}

bool insertSlotsUnchecked(session::Section& section, const std::size_t index, const std::span<const ChordSlot> slots,
                          const SegmentSource segmentSource)
{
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

double lengthOfInBeats(const std::span<const ChordSlot> slots)
{
    return std::ranges::fold_left(slots | std::views::transform(&ChordSlot::lengthBeats), 0.0, std::plus{});
}

ChordSlot eraseSlot(session::Section& section, const std::size_t index)
{
    ChordSlot erased = std::move(section.slots[index]);
    section.slots.erase(section.slots.begin() + static_cast<std::ptrdiff_t>(index));
    return erased;
}

bool isOnlySlot(const Repeat& repeat, const SectionSegment& sectionSegment)
{
    if (std::holds_alternative<segment::RepeatBody>(sectionSegment))
    {
        return repeat.bodySlotCount == 1;
    }
    const auto* const ending = std::get_if<segment::RepeatEnding>(&sectionSegment);
    return ending && repeat.endings[ending->index].slotCount == 1;
}

void removeRepeatSegment(session::Section& section, const SectionSegment& sectionSegment)
{
    auto& endings = section.repeat->endings;
    if (const auto* const ending = std::get_if<segment::RepeatEnding>(&sectionSegment))
    {
        endings.erase(endings.begin() + static_cast<std::ptrdiff_t>(ending->index));
    }
    else
    {
        section.repeat.reset();
    }
}

ChordSlot removeSlot(session::Section& section, const std::size_t index)
{
    if (removingLeavesRest(section, index))
    {
        auto& [chord, lengthBeats] = section.slots[index];
        return {.chord = std::exchange(chord, std::nullopt), .lengthBeats = lengthBeats};
    }
    if (section.repeat)
    {
        if (const auto sectionSegment = segmentOf(*section.repeat, index); isOnlySlot(*section.repeat, sectionSegment))
        {
            removeRepeatSegment(section, sectionSegment);
        }
        else if (auto* const count = slotCountOf(*section.repeat, sectionSegment))
        {
            --*count;
        }
    }
    return eraseSlot(section, index);
}

bool moveInPlaceIsNoOp(const session::Section& section, const std::size_t index)
{
    return !section.repeat || isOnlySlot(*section.repeat, segmentOf(*section.repeat, index));
}

} // namespace

bool insertSlotUnchecked(session::Section& section, const std::size_t index, ChordSlot slot,
                         const SegmentSource segmentSource)
{
    return insertSlotsUnchecked(section, index, std::array{std::move(slot)}, segmentSource);
}

bool removingLeavesRest(const session::Section& section, const std::size_t index)
{
    if (!section.repeat || section.repeat->endings.empty() || !section.slots[index].chord)
    {
        return false;
    }
    return isOnlySlot(*section.repeat, segmentOf(*section.repeat, index));
}

std::size_t indexAfterRemoving(const session::Section& section, const std::size_t from, const std::size_t index)
{
    if (removingLeavesRest(section, from))
    {
        return index;
    }
    return indexAfterErasing(index, std::array{from});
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

bool canLengthenBy(const session::Section& section, const double beats, const theory::Meter& songMeter)
{
    return beats < beatsLeft(section, songMeter) + theory::kBeatTolerance;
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

namespace
{

double insertedBarLengthInBeats(const session::Section& section, const std::size_t index,
                                const theory::Meter& songMeter)
{
    return std::min(barLengthInBeatsAt(section, index, songMeter), kMaxSlotBeats);
}

} // namespace

bool canInsertBar(const session::Section& section, const std::size_t index, const theory::Meter& songMeter)
{
    return canLengthenBy(section, insertedBarLengthInBeats(section, index, songMeter), songMeter);
}

bool isRestAt(const session::Section& section, const std::size_t index)
{
    return index < section.slots.size() && !section.slots[index].chord;
}

namespace
{

bool insertOneBar(session::Section& section, const std::size_t index, std::optional<Chord> chord,
                  const theory::Meter& songMeter, const SegmentSource segmentSource)
{
    const double lengthBeats = insertedBarLengthInBeats(section, index, songMeter);
    if (!isValidSlotLength(lengthBeats) || !canInsertBar(section, index, songMeter))
    {
        return false;
    }
    return insertSlotUnchecked(section, index, {.chord = std::move(chord), .lengthBeats = lengthBeats}, segmentSource);
}

} // namespace

bool insertChord(session::Section& section, const std::size_t index, Chord chord, const theory::Meter& songMeter,
                 const SegmentSource segmentSource)
{
    return hasPlayableNotes(chord) && insertOneBar(section, index, std::move(chord), songMeter, segmentSource);
}

std::size_t insertSlots(session::Section& section, const std::size_t index, const std::span<const ChordSlot> slots,
                        const theory::Meter& songMeter, const SegmentSource segmentSource)
{
    const std::size_t count = slotCountWithin(slots, beatsLeft(section, songMeter));
    return insertSlotsUnchecked(section, index, slots.first(count), segmentSource) ? count : 0;
}

bool insertRest(session::Section& section, const std::size_t index, const theory::Meter& songMeter,
                const SegmentSource segmentSource)
{
    return insertOneBar(section, index, std::nullopt, songMeter, segmentSource);
}

void deleteSlot(session::Section& section, const std::size_t index)
{
    if (index >= section.slots.size())
    {
        return;
    }
    removeSlot(section, index);
}

namespace
{

bool isInEnding(const session::Section& section, const std::size_t index)
{
    return section.repeat && std::holds_alternative<segment::RepeatEnding>(segmentOf(*section.repeat, index));
}

bool isLastSlotAfterRepeat(const session::Section& section, const std::size_t index)
{
    const bool last = index + 1 == section.slots.size();
    return last && (!section.repeat || index >= section.repeat->end());
}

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

// Repeat signs stand only at the body's ends, so a move that crosses no sign keeps a slot inside or outside the body.
bool staysInsideOrOutsideBody(const session::Section& section, const std::span<const std::size_t> from,
                              const std::size_t to, const SegmentSource segmentSource)
{
    if (!section.repeat)
    {
        return true;
    }
    const auto& repeat = *section.repeat;
    const bool intoBody = std::holds_alternative<segment::RepeatBody>(segmentForInsert(repeat, to, segmentSource));
    return std::ranges::all_of(
        from, [&](const std::size_t index)
        { return std::holds_alternative<segment::RepeatBody>(segmentOf(repeat, index)) == intoBody; });
}

bool dropLeavesSlotsInPlace(const session::Section& section, const std::span<const std::size_t> from,
                            const std::size_t to, const SegmentSource segmentSource)
{
    const bool contiguous = from.back() - from.front() + 1 == from.size();
    return contiguous && from.front() <= to && to <= from.back() &&
           staysInsideOrOutsideBody(section, from, to, segmentSource);
}

} // namespace

std::size_t indexAfterErasing(const std::size_t index, const std::span<const std::size_t> erased)
{
    return index - static_cast<std::size_t>(std::ranges::lower_bound(erased, index) - erased.begin());
}

namespace
{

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

} // namespace

InsertPoint insertPointForMove(const session::Section& section, const std::span<const std::size_t> movedSlots,
                               const InsertPoint target)
{
    auto sectionWithoutMovedSlots = section;
    const auto erased = removeSlots(sectionWithoutMovedSlots, movedSlots);
    return insertPointAfterRemoving(section, sectionWithoutMovedSlots, erased, target);
}

std::vector<ChordSlot> slotsAt(const session::Section& section, const std::span<const std::size_t> indices)
{
    return indicesInRange(section, indices) |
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
    if (isInEnding(section, *lastSelected))
    {
        return {.index = section.repeat->end()};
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

void deleteSlots(session::Section& section, const std::span<const std::size_t> indices)
{
    removeSlots(section, indices);
}

void cutSlots(session::Section& section, const std::span<const std::size_t> indices)
{
    auto cut = indicesInRange(section, indices);
    while (!cut.empty() && isLastSlotAfterRepeat(section, cut.back()))
    {
        removeSlot(section, cut.back());
        cut.pop_back();
    }
    for (const auto index : cut)
    {
        section.slots[index].chord.reset();
    }
}

bool canMultiplySlotLengths(const session::Section& section, const std::span<const std::size_t> indices,
                            const double factor, const double shortestBeats, const theory::Meter& songMeter)
{
    const auto slots = slotsAt(section, indices);
    const auto staysValid = [&](const ChordSlot& slot)
    {
        const double newLength = slot.lengthBeats * factor;
        return isValidSlotLength(newLength) &&
               (newLength > shortestBeats || math::almostEqual(newLength, shortestBeats));
    };
    const double addedBeats = lengthOfInBeats(slots) * (factor - 1.0);
    return std::ranges::all_of(slots, staysValid) && canLengthenBy(section, addedBeats, songMeter);
}

void multiplySlotLengths(session::Section& section, const std::span<const std::size_t> indices, const double factor)
{
    for (const auto index : indicesInRange(section, indices))
    {
        section.slots[index].lengthBeats *= factor;
    }
}

std::optional<std::size_t> moveSlots(session::Section& section, const std::span<const std::size_t> from,
                                     const std::size_t to, const theory::Meter& songMeter,
                                     const SegmentSource segmentSource)
{
    const auto moved = indicesInRange(section, from);
    if (moved.empty() || dropLeavesSlotsInPlace(section, moved, to, segmentSource))
    {
        return std::nullopt;
    }
    const auto slots = slotsAt(section, moved);
    auto result = section;
    const auto erased = removeSlots(result, moved);
    const auto point = insertPointAfterRemoving(section, result, erased, {.index = to, .segmentSource = segmentSource});
    if (!insertSlotsUnchecked(result, point.index, slots, point.segmentSource) || result == section ||
        !canLengthenBy(section, result.lengthBeats() - section.lengthBeats(), songMeter))
    {
        return std::nullopt;
    }
    section = std::move(result);
    return point.index;
}

std::vector<std::size_t> slotsErasedByMove(const session::Section& section, const std::span<const std::size_t> from)
{
    auto result = section;
    return removeSlots(result, from);
}

bool canInsertSlotsFrom(const session::Section& section, const std::span<const std::size_t> from, const bool copying,
                        const theory::Meter& songMeter)
{
    const double addedBeats = lengthOfInBeats(slotsAt(section, from));
    const double erasedBeats = copying ? 0.0 : lengthOfInBeats(slotsAt(section, slotsErasedByMove(section, from)));
    return canLengthenBy(section, addedBeats - erasedBeats, songMeter);
}

std::optional<std::size_t> copySlots(session::Section& section, const std::span<const std::size_t> from,
                                     const std::size_t to, const theory::Meter& songMeter,
                                     const SegmentSource segmentSource)
{
    const auto slots = slotsAt(section, from);
    if (slots.empty() || !canLengthenBy(section, lengthOfInBeats(slots), songMeter) ||
        !insertSlotsUnchecked(section, to, slots, segmentSource))
    {
        return std::nullopt;
    }
    return to;
}

bool moveSlot(session::Section& section, const std::size_t from, const std::size_t to, const theory::Meter& songMeter,
              const SegmentSource segmentSource)
{
    if (from >= section.slots.size())
    {
        return false;
    }
    const bool leavesRest = removingLeavesRest(section, from);
    if (leavesRest && !canLengthenBy(section, section.slots[from].lengthBeats, songMeter))
    {
        return false;
    }
    if (const std::size_t slotCountAfterRemoving = section.slots.size() - (leavesRest ? 0 : 1);
        to > slotCountAfterRemoving)
    {
        return false;
    }
    if (from == to && moveInPlaceIsNoOp(section, from))
    {
        return false;
    }
    return insertSlotUnchecked(section, to, removeSlot(section, from), segmentSource);
}

bool copySlot(session::Section& section, const std::size_t from, const std::size_t to, const theory::Meter& songMeter,
              const SegmentSource segmentSource)
{
    if (from >= section.slots.size() || !canLengthenBy(section, section.slots[from].lengthBeats, songMeter))
    {
        return false;
    }
    return insertSlotUnchecked(section, to, section.slots[from], segmentSource);
}

std::optional<std::size_t> moveSlotOnto(session::Section& section, const std::size_t from, const std::size_t replaced)
{
    if (!copySlotOnto(section, from, replaced))
    {
        return std::nullopt;
    }
    const auto replacedAfterRemoving = indexAfterRemoving(section, from, replaced);
    removeSlot(section, from);
    return replacedAfterRemoving;
}

bool copySlotOnto(session::Section& section, const std::size_t from, const std::size_t replaced)
{
    return from != replaced && from < section.slots.size() &&
           replaceChord(section, replaced, section.slots[from].chord);
}

bool replaceChord(session::Section& section, const std::size_t index, std::optional<Chord> chord)
{
    if (index >= section.slots.size())
    {
        return false;
    }
    section.slots[index].chord = std::move(chord);
    return true;
}

namespace
{

double latestSlotEndBeats(const session::Section& section, const std::size_t index, const double gridStepBeats,
                          const theory::Meter& songMeter)
{
    const double currentEnd = section.startBeatsOf(index + 1);
    const double latestEndInSection =
        std::max(theory::lastGridLineUpTo(currentEnd + beatsLeft(section, songMeter), gridStepBeats), currentEnd);
    const double latestEndOfLongestSlot =
        theory::lastGridLineUpTo(section.startBeatsOf(index) + kMaxSlotBeats, gridStepBeats);
    return std::min(latestEndOfLongestSlot, latestEndInSection);
}

} // namespace

void resizeSlot(session::Section& section, const std::size_t index, const double lengthBeats,
                const double gridStepBeats, const theory::Meter& songMeter)
{
    if (index >= section.slots.size())
    {
        return;
    }
    if (!std::isfinite(lengthBeats) || !std::isfinite(gridStepBeats) || gridStepBeats <= 0.0)
    {
        return;
    }
    const double startBeats = section.startBeatsOf(index);
    const double earliestEnd = theory::firstGridLineFrom(startBeats + gridStepBeats, gridStepBeats);
    const double latestEnd = latestSlotEndBeats(section, index, gridStepBeats, songMeter);
    if (earliestEnd > latestEnd)
    {
        return;
    }
    const double endBeats =
        std::clamp(theory::nearestGridLine(startBeats + lengthBeats, gridStepBeats), earliestEnd, latestEnd);
    section.slots[index].lengthBeats = endBeats - startBeats;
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
    const double endBeats = section.startBeatsOf(index + 1);
    const double earliestStart = std::max(theory::firstGridLineFrom(previousStart + gridStepBeats, gridStepBeats),
                                          theory::firstGridLineFrom(endBeats - kMaxSlotBeats, gridStepBeats));
    const double latestStart = std::min(theory::lastGridLineUpTo(endBeats - gridStepBeats, gridStepBeats),
                                        theory::lastGridLineUpTo(previousStart + kMaxSlotBeats, gridStepBeats));
    if (earliestStart > latestStart)
    {
        return;
    }
    const double newStart = std::clamp(theory::nearestGridLine(startBeats, gridStepBeats), earliestStart, latestStart);
    section.slots[index - 1].lengthBeats = newStart - previousStart;
    section.slots[index].lengthBeats = endBeats - newStart;
}

} // namespace guitarcomposer::progression
