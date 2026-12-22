// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/Section.h"

#include "engine/text/Characters.h"
#include "engine/text/Search.h"
#include "engine/theory/time/Beats.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <random>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>

namespace guitarcomposer::session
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

bool insertSlot(Section& section, const std::size_t index, ChordSlot slot, const SegmentSource segmentSource)
{
    if (index > section.slots.size())
    {
        return false;
    }
    if (section.repeat)
    {
        if (auto* const count = slotCountOf(*section.repeat, segmentForInsert(*section.repeat, index, segmentSource)))
        {
            ++*count;
        }
    }
    section.slots.insert(section.slots.begin() + static_cast<std::ptrdiff_t>(index), std::move(slot));
    return true;
}

ChordSlot eraseSlot(Section& section, const std::size_t index)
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

void removeRepeatSegment(Section& section, const SectionSegment& sectionSegment)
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

ChordSlot removeSlot(Section& section, const std::size_t index)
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

bool moveInPlaceIsNoOp(const Section& section, const std::size_t index)
{
    return !section.repeat || isOnlySlot(*section.repeat, segmentOf(*section.repeat, index));
}

} // namespace

std::size_t Repeat::bodyEnd() const
{
    return startSlot + bodySlotCount;
}

std::size_t Repeat::endingStart(const std::size_t ending) const
{
    return std::ranges::fold_left(endings | std::views::take(ending) | std::views::transform(&Ending::slotCount),
                                  bodyEnd(), std::plus{});
}

std::size_t Repeat::endingEnd(const std::size_t ending) const
{
    return endingStart(ending + 1);
}

std::size_t Repeat::end() const
{
    return endingStart(endings.size());
}

std::optional<std::size_t> Repeat::endingForPass(const std::int32_t pass) const
{
    const auto found =
        std::ranges::find_if(endings, [pass](const Ending& ending) { return ending.passes.contains(pass); });
    if (found == endings.end())
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(found - endings.begin());
}

double Section::lengthBeats() const
{
    return startBeatsOf(slots.size());
}

double Section::startBeatsOf(const std::size_t index) const
{
    return std::ranges::fold_left(slots | std::views::take(index) | std::views::transform(&ChordSlot::lengthBeats), 0.0,
                                  std::plus{});
}

theory::Meter sectionMeter(const Section& section, const theory::Meter& songMeter)
{
    return section.meter.value_or(songMeter);
}

bool removingLeavesRest(const Section& section, const std::size_t index)
{
    if (!section.repeat || section.repeat->endings.empty() || !section.slots[index].chord)
    {
        return false;
    }
    return isOnlySlot(*section.repeat, segmentOf(*section.repeat, index));
}

bool canInsertSlotFrom(const Section& section, const std::size_t from, const bool copying)
{
    return canInsertSlotsFrom(section, std::array{from}, copying);
}

std::size_t indexAfterRemoving(const Section& section, const std::size_t from, const std::size_t index)
{
    if (removingLeavesRest(section, from))
    {
        return index;
    }
    return indexAfterErasing(index, std::array{from});
}

double barLengthBeatsAt(const Section& section, const std::size_t index, const theory::Meter& songMeter)
{
    const auto meter = sectionMeter(section, songMeter);
    return theory::barLengthBeats(theory::signatureAt(meter, section.startBeatsOf(index)));
}

bool isValidSlotLength(const double lengthBeats)
{
    return lengthBeats > 0.0 && lengthBeats <= kMaxSlotBeats;
}

bool isValidSectionMeter(const theory::Meter& meter)
{
    constexpr double kLongestSectionBeats = static_cast<double>(kMaxSlotsPerSection) * kMaxSlotBeats;
    return theory::isValid(meter) && std::ranges::all_of(meter.changes, [](const theory::TimeSignature& change)
                                                         { return change.startBeats < kLongestSectionBeats; });
}

bool isFull(const Section& section)
{
    return section.slots.size() >= kMaxSlotsPerSection;
}

std::size_t freeSlotCount(const Section& section)
{
    return isFull(section) ? 0 : kMaxSlotsPerSection - section.slots.size();
}

bool isRestAt(const Section& section, const std::size_t index)
{
    return index < section.slots.size() && !section.slots[index].chord;
}

namespace
{

bool insertOneBar(Section& section, const std::size_t index, std::optional<SessionChord> chord,
                  const theory::Meter& songMeter, const SegmentSource segmentSource)
{
    const double lengthBeats = std::min(barLengthBeatsAt(section, index, songMeter), kMaxSlotBeats);
    if (isFull(section) || !isValidSlotLength(lengthBeats))
    {
        return false;
    }
    return insertSlot(section, index, {.chord = std::move(chord), .lengthBeats = lengthBeats}, segmentSource);
}

} // namespace

bool insertChord(Section& section, const std::size_t index, SessionChord chord, const theory::Meter& songMeter,
                 const SegmentSource segmentSource)
{
    return hasPlayableNotes(chord) && insertOneBar(section, index, std::move(chord), songMeter, segmentSource);
}

std::size_t insertSlots(Section& section, const std::size_t index, const std::span<const ChordSlot> slots,
                        const SegmentSource segmentSource)
{
    if (index > section.slots.size())
    {
        return 0;
    }
    const std::size_t fitting = std::min(slots.size(), freeSlotCount(section));
    for (const auto& slot : slots.first(fitting) | std::views::reverse)
    {
        insertSlot(section, index, slot, segmentSource);
    }
    return fitting;
}

bool insertNoChord(Section& section, const std::size_t index, const theory::Meter& songMeter,
                   const SegmentSource segmentSource)
{
    return insertOneBar(section, index, std::nullopt, songMeter, segmentSource);
}

void deleteSlot(Section& section, const std::size_t index)
{
    if (index >= section.slots.size())
    {
        return;
    }
    removeSlot(section, index);
}

namespace
{

bool isInEnding(const Section& section, const std::size_t index)
{
    return section.repeat && std::holds_alternative<segment::RepeatEnding>(segmentOf(*section.repeat, index));
}

bool isLastSlotAfterRepeat(const Section& section, const std::size_t index)
{
    const bool last = index + 1 == section.slots.size();
    return last && (!section.repeat || index >= section.repeat->end());
}

std::vector<std::size_t> indicesInRange(const Section& section, const std::span<const std::size_t> indices)
{
    return {indices.begin(),
            std::ranges::find_if(indices, [&](const std::size_t index) { return index >= section.slots.size(); })};
}

std::vector<std::size_t> removeSlots(Section& section, const std::span<const std::size_t> indices)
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

// Signs stand only at the body's ends, so crossing another boundary is no move.
bool staysInsideOrOutsideBody(const Section& section, const std::span<const std::size_t> from, const std::size_t to,
                              const SegmentSource segmentSource)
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

bool dropLeavesSlotsInPlace(const Section& section, const std::span<const std::size_t> from, const std::size_t to,
                            const SegmentSource segmentSource)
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

InsertPoint insertPointAfterRemoving(const Section& section, const Section& sectionWithoutMovedSlots,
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

InsertPoint insertPointForMove(const Section& section, const std::span<const std::size_t> movedSlots,
                               const InsertPoint target)
{
    auto sectionWithoutMovedSlots = section;
    const auto erased = removeSlots(sectionWithoutMovedSlots, movedSlots);
    return insertPointAfterRemoving(section, sectionWithoutMovedSlots, erased, target);
}

std::vector<ChordSlot> slotsAt(const Section& section, const std::span<const std::size_t> indices)
{
    return indicesInRange(section, indices) |
           std::views::transform([&](const std::size_t index) { return section.slots[index]; }) |
           std::ranges::to<std::vector>();
}

SlotRange pasteSlots(Section& section, const std::optional<std::size_t> after, const std::span<const ChordSlot> slots)
{
    if (!after)
    {
        return {.first = section.slots.size(), .count = insertSlots(section, section.slots.size(), slots)};
    }
    if (isInEnding(section, *after))
    {
        const auto first = section.repeat->end();
        return {.first = first, .count = insertSlots(section, first, slots)};
    }
    const auto first = *after + 1;
    return {.first = first, .count = insertSlots(section, first, slots, SegmentSource::PreviousSlot)};
}

void deleteSlots(Section& section, const std::span<const std::size_t> indices)
{
    removeSlots(section, indices);
}

void cutSlots(Section& section, const std::span<const std::size_t> indices)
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

bool canMultiplySlotLengths(const Section& section, const std::span<const std::size_t> indices, const double factor,
                            const double shortestBeats)
{
    return std::ranges::all_of(slotsAt(section, indices),
                               [&](const ChordSlot& slot)
                               {
                                   const double newLength = slot.lengthBeats * factor;
                                   return isValidSlotLength(newLength) &&
                                          (newLength > shortestBeats || math::almostEqual(newLength, shortestBeats));
                               });
}

void multiplySlotLengths(Section& section, const std::span<const std::size_t> indices, const double factor)
{
    for (const auto index : indicesInRange(section, indices))
    {
        section.slots[index].lengthBeats *= factor;
    }
}

std::optional<std::size_t> moveSlots(Section& section, const std::span<const std::size_t> from, const std::size_t to,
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
    if (insertSlots(result, point.index, slots, point.segmentSource) != slots.size() || result == section)
    {
        return std::nullopt;
    }
    section = std::move(result);
    return point.index;
}

std::vector<std::size_t> slotsErasedByMove(const Section& section, const std::span<const std::size_t> from)
{
    auto result = section;
    return removeSlots(result, from);
}

bool canInsertSlotsFrom(const Section& section, const std::span<const std::size_t> from, const bool copying)
{
    const auto count = indicesInRange(section, from).size();
    const auto added = copying ? count : count - slotsErasedByMove(section, from).size();
    return added <= freeSlotCount(section);
}

std::optional<std::size_t> copySlots(Section& section, const std::span<const std::size_t> from, const std::size_t to,
                                     const SegmentSource segmentSource)
{
    const auto slots = slotsAt(section, from);
    if (slots.empty() || !canInsertSlotsFrom(section, from, true) ||
        insertSlots(section, to, slots, segmentSource) != slots.size())
    {
        return std::nullopt;
    }
    return to;
}

bool moveSlot(Section& section, const std::size_t from, const std::size_t to, const SegmentSource segmentSource)
{
    if (from >= section.slots.size())
    {
        return false;
    }
    if (!canInsertSlotFrom(section, from, false))
    {
        return false;
    }
    const bool leavesRest = removingLeavesRest(section, from);
    if (const std::size_t slotCountAfterRemoving = section.slots.size() - (leavesRest ? 0 : 1);
        to > slotCountAfterRemoving)
    {
        return false;
    }
    if (from == to && moveInPlaceIsNoOp(section, from))
    {
        return false;
    }
    return insertSlot(section, to, removeSlot(section, from), segmentSource);
}

bool copySlot(Section& section, const std::size_t from, const std::size_t to, const SegmentSource segmentSource)
{
    if (from >= section.slots.size() || !canInsertSlotFrom(section, from, true))
    {
        return false;
    }
    return insertSlot(section, to, section.slots[from], segmentSource);
}

std::optional<std::size_t> moveSlotOnto(Section& section, const std::size_t from, const std::size_t replaced)
{
    if (!copySlotOnto(section, from, replaced))
    {
        return std::nullopt;
    }
    const auto replacedAfterRemoving = indexAfterRemoving(section, from, replaced);
    removeSlot(section, from);
    return replacedAfterRemoving;
}

bool copySlotOnto(Section& section, const std::size_t from, const std::size_t replaced)
{
    return from != replaced && from < section.slots.size() &&
           replaceChord(section, replaced, section.slots[from].chord);
}

bool replaceChord(Section& section, const std::size_t index, std::optional<SessionChord> chord)
{
    if (index >= section.slots.size())
    {
        return false;
    }
    section.slots[index].chord = std::move(chord);
    return true;
}

void resizeSlot(Section& section, const std::size_t index, const double lengthBeats, const double gridStepBeats)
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
    const double latestEnd = theory::lastGridLineUpTo(startBeats + kMaxSlotBeats, gridStepBeats);
    if (earliestEnd > latestEnd)
    {
        return;
    }
    const double endBeats =
        std::clamp(theory::nearestGridLine(startBeats + lengthBeats, gridStepBeats), earliestEnd, latestEnd);
    section.slots[index].lengthBeats = endBeats - startBeats;
}

void moveSlotStart(Section& section, const std::size_t index, const double startBeats, const double gridStepBeats)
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

namespace
{

// Four device seed values keep two plugin instances from sharing an id sequence.
std::mt19937_64 seededGenerator()
{
    std::random_device device;
    std::seed_seq seed{device(), device(), device(), device()};
    return std::mt19937_64(seed);
}

} // namespace

SectionId newSectionId()
{
    thread_local auto generator = seededGenerator();
    std::uint64_t id = 0;
    while (id == 0)
    {
        id = generator();
    }
    return SectionId{id};
}

namespace
{

// Naming every member makes a new Section field fail to compile here, so equality can't miss it.
auto contentsOf(const Section& section)
{
    const auto& [id, name, role, moods, meter, slots, repeat] = section;
    return std::tie(name, role, moods, meter, slots, repeat);
}

} // namespace

bool Section::operator==(const Section& other) const
{
    return contentsOf(*this) == contentsOf(other);
}

void clearSection(Section& section)
{
    section = Section{.id = section.id, .name = std::move(section.name)};
}

bool isCleared(const Section& section)
{
    return section == Section{.name = section.name};
}

bool hasChords(const Section& section)
{
    return std::ranges::any_of(section.slots, [](const ChordSlot& slot) { return slot.chord.has_value(); });
}

bool isIncluded(const Section& section, const std::span<const SectionId> sections)
{
    return sections.empty() || std::ranges::contains(sections, section.id);
}

std::string sectionNameFrom(const std::string_view name)
{
    return std::string(text::trimmed(text::firstCharacters(text::trimmed(name), kMaxSectionNameLength)));
}

bool renameSection(Section& section, const std::string_view name)
{
    auto kept = sectionNameFrom(name);
    if (kept.empty())
    {
        return false;
    }
    section.name = std::move(kept);
    return true;
}

} // namespace guitarcomposer::session
