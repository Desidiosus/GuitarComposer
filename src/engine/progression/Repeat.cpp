// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/Repeat.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace guitarcomposer::progression
{
namespace
{

bool validPassCount(const std::int32_t passCount)
{
    return passCount >= kMinPassCount && passCount <= kMaxPassCount;
}

void addRestUpToBarLine(session::Section& section, const theory::Meter& meter, const std::size_t index)
{
    const double beats = section.startBeatsOf(index);
    const double gap = theory::nextBarLine(meter, beats) - beats;
    insertSlotUnchecked(section, index, {.lengthBeats = gap}, SegmentSource::PreviousSlot);
}

constexpr std::size_t kBarLineIndexCount = 3;

std::array<std::optional<std::size_t>, kBarLineIndexCount> barLineIndices(const Repeat& repeat)
{
    return {repeat.startSlot, repeat.hasEndings() ? std::optional(repeat.bodyEnd()) : std::nullopt, repeat.end()};
}

bool wasNewOrOnBarLine(const session::Section& before, const theory::Meter& meter, const std::size_t sign)
{
    if (!before.repeat)
    {
        return true;
    }
    const auto index = barLineIndices(*before.repeat)[sign];
    return !index || isBarLineAt(before, meter, *index);
}

std::vector<std::size_t> alignSignsToBarLines(session::Section& section, const session::Section& before,
                                              const theory::Meter& meter)
{
    std::vector<std::size_t> addedRests;
    if (!section.repeat)
    {
        return addedRests;
    }
    for (std::size_t sign = 0; sign < kBarLineIndexCount; ++sign)
    {
        const auto index = barLineIndices(*section.repeat)[sign];
        if (index && wasNewOrOnBarLine(before, meter, sign) && !isBarLineAt(section, meter, *index))
        {
            addRestUpToBarLine(section, meter, *index);
            addedRests.push_back(*index);
        }
    }
    return addedRests;
}

std::optional<std::size_t> newFirstEndingStart(const session::Section& section, const theory::Meter& songMeter,
                                               const std::size_t firstSelected)
{
    if (!section.repeat || section.repeat->hasEndings())
    {
        return std::nullopt;
    }
    const auto& repeat = *section.repeat;
    if (firstSelected >= repeat.end())
    {
        return std::nullopt;
    }
    const auto start = wholeBarsAround(section, songMeter, {.first = firstSelected, .count = 1}).first;
    return start > repeat.startSlot ? std::optional(start) : std::nullopt;
}

bool canMoveSign(const session::Section& section, const theory::Meter& songMeter, const std::size_t startSlot,
                 const std::size_t endSlot, const std::size_t movedSlot)
{
    const auto meter = session::sectionMeter(section, songMeter);
    return endSlot <= section.slots.size() && isBarLineAt(section, meter, movedSlot) &&
           theory::spansWholeBar(meter, theory::nextBarLine(meter, section.startBeatsOf(startSlot)),
                                 section.startBeatsOf(endSlot));
}

} // namespace

bool isValidRepeat(const Repeat& repeat, const std::size_t slotCount)
{
    return validPassCount(repeat.passCount) && repeat.bodySlotCount >= 1 && repeat.end() <= slotCount;
}

void wrapInRepeat(session::Section& section, const std::size_t startSlot, const std::size_t slotCount,
                  const std::int32_t passCount)
{
    if (section.repeat || slotCount == 0 || startSlot + slotCount > section.slots.size() || !validPassCount(passCount))
    {
        return;
    }
    section.repeat = Repeat{.startSlot = startSlot, .bodySlotCount = slotCount, .passCount = passCount};
}

void removeRepeat(session::Section& section)
{
    section.repeat.reset();
}

bool isBarLineAt(const session::Section& section, const theory::Meter& meter, const std::size_t index)
{
    return theory::isOnBarLine(meter, section.startBeatsOf(index));
}

std::int32_t barNumberAt(const session::Section& section, const theory::Meter& meter, const std::size_t index)
{
    return theory::barStartAt(meter, section.startBeatsOf(index)).bar;
}

SlotRange wholeBarsAround(const session::Section& section, const theory::Meter& songMeter, const SlotRange range)
{
    const auto meter = session::sectionMeter(section, songMeter);
    const std::size_t slotCount = section.slots.size();
    std::size_t first = std::min(range.first, slotCount);
    while (first > 0 && !isBarLineAt(section, meter, first))
    {
        --first;
    }
    std::size_t end = std::min(range.end(), slotCount);
    while (end < slotCount && !isBarLineAt(section, meter, end))
    {
        ++end;
    }
    return {.first = first, .count = end - first};
}

SlotRange selectionRange(const session::Section& section, const std::span<const std::size_t> selected)
{
    if (selected.empty())
    {
        return {.first = 0, .count = section.slots.size()};
    }
    return {.first = selected.front(), .count = selected.back() - selected.front() + 1};
}

bool canChangeRepeat(const session::Section& section)
{
    return section.repeat.has_value() || hasChords(section);
}

bool toggleRepeat(session::Section& section, const theory::Meter& songMeter,
                  const std::span<const std::size_t> selected)
{
    if (section.repeat)
    {
        removeRepeat(section);
        return true;
    }
    const auto bars = wholeBarsAround(section, songMeter, selectionRange(section, selected));
    auto repeated = section;
    wrapInRepeat(repeated, bars.first, bars.count, kMinPassCount);
    if (!alignMovedSignsToBarLines(repeated, section, songMeter))
    {
        return false;
    }
    section = std::move(repeated);
    return true;
}

std::optional<std::vector<std::size_t>>
alignMovedSignsToBarLines(session::Section& section, const session::Section& before, const theory::Meter& songMeter)
{
    auto aligned = section;
    auto addedRests = alignSignsToBarLines(aligned, before, session::sectionMeter(section, songMeter));
    if (!canLengthenBy(before, aligned.lengthBeats() - before.lengthBeats(), songMeter))
    {
        return std::nullopt;
    }
    section = std::move(aligned);
    return addedRests;
}

void setPassCount(session::Section& section, const std::int32_t passCount)
{
    if (section.repeat && validPassCount(passCount))
    {
        section.repeat->passCount = passCount;
    }
}

bool canAddEndingsAt(const session::Section& section, const theory::Meter& songMeter, const std::size_t firstSelected)
{
    return newFirstEndingStart(section, songMeter, firstSelected).has_value();
}

void addEndingsAt(session::Section& section, const theory::Meter& songMeter, const std::size_t firstSelected)
{
    if (const auto start = newFirstEndingStart(section, songMeter, firstSelected))
    {
        auto& repeat = *section.repeat;
        repeat.firstEndingSlotCount = repeat.end() - *start;
        repeat.bodySlotCount = *start - repeat.startSlot;
    }
}

void removeEndings(session::Section& section)
{
    if (section.repeat)
    {
        auto& repeat = *section.repeat;
        repeat.bodySlotCount += std::exchange(repeat.firstEndingSlotCount, 0);
    }
}

std::int32_t firstEndingBarCount(const session::Section& section, const theory::Meter& meter)
{
    const auto& repeat = *section.repeat;
    const std::int32_t firstBarNumber = barNumberAt(section, meter, repeat.bodyEnd());
    const std::int32_t barNumberAfterRepeat = barNumberAt(section, meter, repeat.end());
    return std::max(1, barNumberAfterRepeat - firstBarNumber);
}

bool canMoveRepeatStart(const session::Section& section, const theory::Meter& songMeter, const std::size_t firstSlot)
{
    return section.repeat && firstSlot < section.repeat->bodyEnd() &&
           canMoveSign(section, songMeter, firstSlot, section.repeat->bodyEnd(), firstSlot);
}

bool canMoveRepeatEnd(const session::Section& section, const theory::Meter& songMeter, const std::size_t endSlot)
{
    return section.repeat && endSlot > section.repeat->startSlot &&
           canMoveSign(section, songMeter, section.repeat->startSlot, endSlot, endSlot);
}

void moveRepeatStart(session::Section& section, const std::size_t firstSlot)
{
    if (!section.repeat || firstSlot >= section.repeat->bodyEnd())
    {
        return;
    }
    auto& repeat = *section.repeat;
    repeat.bodySlotCount = repeat.bodyEnd() - firstSlot;
    repeat.startSlot = firstSlot;
}

void moveRepeatEnd(session::Section& section, const std::size_t endSlot)
{
    if (!section.repeat || endSlot <= section.repeat->startSlot || endSlot > section.slots.size())
    {
        return;
    }
    auto& repeat = *section.repeat;
    if (!repeat.hasEndings() || movingRepeatEndRemovesEndings(section, endSlot))
    {
        repeat.bodySlotCount = endSlot - repeat.startSlot;
        repeat.firstEndingSlotCount = 0;
        return;
    }
    repeat.firstEndingSlotCount = endSlot - repeat.bodyEnd();
}

bool movingRepeatEndRemovesEndings(const session::Section& section, const std::size_t endSlot)
{
    return hasEndings(section) && endSlot <= section.repeat->bodyEnd();
}

} // namespace guitarcomposer::progression
