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

bool hasEnding(const session::Section& section, const std::size_t ending)
{
    return section.repeat && ending < section.repeat->endings.size();
}

bool validPasses(const Repeat& repeat, const std::set<std::int32_t>& passes)
{
    return !passes.empty() && *passes.begin() >= 1 && *passes.rbegin() <= repeat.passCount;
}

void removeEndingUnchecked(session::Section& section, const std::size_t ending)
{
    auto& repeat = *section.repeat;
    const auto slots = section.slots.begin();
    const auto start = static_cast<std::ptrdiff_t>(repeat.endingStart(ending));
    const auto count = static_cast<std::ptrdiff_t>(repeat.endings[ending].slotCount);
    std::ranges::rotate(slots + start, slots + start + count, slots + static_cast<std::ptrdiff_t>(repeat.end()));
    repeat.endings.erase(repeat.endings.begin() + static_cast<std::ptrdiff_t>(ending));
}

void removeEmptyEndings(session::Section& section)
{
    const auto& endings = section.repeat->endings;
    for (std::size_t ending = endings.size(); ending-- > 0;)
    {
        if (endings[ending].passes.empty())
        {
            removeEndingUnchecked(section, ending);
        }
    }
}

void removePassesFromOtherEndings(session::Section& section, const std::size_t owner)
{
    auto& endings = section.repeat->endings;
    for (std::size_t ending = 0; ending < endings.size(); ++ending)
    {
        if (ending != owner)
        {
            for (const std::int32_t pass : endings[owner].passes)
            {
                endings[ending].passes.erase(pass);
            }
        }
    }
    removeEmptyEndings(section);
}

std::optional<std::int32_t> lowestFreePass(const Repeat& repeat)
{
    for (std::int32_t pass = 1; pass <= repeat.passCount; ++pass)
    {
        if (!repeat.endingForPass(pass))
        {
            return pass;
        }
    }
    return std::nullopt;
}

void raisePassCount(Repeat& repeat, const std::int32_t passCount)
{
    const std::int32_t oldFinal = repeat.passCount;
    const auto finalEnding = repeat.endingForPass(oldFinal);
    const auto middleEnding = repeat.endingForPass(oldFinal - 1);
    repeat.passCount = passCount;
    if (!finalEnding)
    {
        return;
    }
    repeat.endings[*finalEnding].passes.erase(oldFinal);
    repeat.endings[*finalEnding].passes.insert(passCount);
    if (middleEnding)
    {
        for (std::int32_t pass = oldFinal; pass < passCount; ++pass)
        {
            repeat.endings[*middleEnding].passes.insert(pass);
        }
    }
}

void lowerPassCount(session::Section& section, const std::int32_t passCount)
{
    auto& repeat = *section.repeat;
    const bool finalHadEnding = repeat.endingForPass(repeat.passCount).has_value();
    repeat.passCount = passCount;
    if (repeat.endings.size() > static_cast<std::size_t>(passCount))
    {
        repeat.endings.resize(static_cast<std::size_t>(passCount));
    }
    for (auto& ending : repeat.endings)
    {
        std::erase_if(ending.passes, [passCount](const std::int32_t pass) { return pass > passCount; });
    }
    if (finalHadEnding)
    {
        for (auto& ending : repeat.endings)
        {
            ending.passes.erase(passCount);
        }
        repeat.endings.back().passes.insert(passCount);
    }
    for (auto& ending : repeat.endings)
    {
        if (ending.passes.empty())
        {
            if (const auto pass = lowestFreePass(repeat))
            {
                ending.passes.insert(*pass);
            }
        }
    }
    removeEmptyEndings(section);
}

bool passesAreDisjoint(const Repeat& repeat)
{
    std::set<std::int32_t> seen;
    for (const auto& ending : repeat.endings)
    {
        for (const std::int32_t pass : ending.passes)
        {
            if (!seen.insert(pass).second)
            {
                return false;
            }
        }
    }
    return true;
}

// A full section has no free slot for the rest, so the previous slot takes up the gap.
std::optional<std::size_t> addRestUpToBarLine(session::Section& section, const theory::Meter& meter,
                                              const std::size_t index)
{
    const double beats = section.startBeatsOf(index);
    const double gap = theory::nextBarLine(meter, beats) - beats;
    const std::array rest{ChordSlot{.lengthBeats = gap}};
    if (insertSlots(section, index, rest, SegmentSource::PreviousSlot) == 1)
    {
        return index;
    }
    auto& before = section.slots[index - 1].lengthBeats;
    if (isValidSlotLength(before + gap))
    {
        before += gap;
    }
    return std::nullopt;
}

// Sign 0 is the start sign. The others close the body and each ending.
std::size_t signCount(const Repeat& repeat)
{
    return repeat.endings.size() + 2;
}

std::size_t indexAtSign(const Repeat& repeat, const std::size_t sign)
{
    return sign == 0 ? repeat.startSlot : repeat.endingStart(sign - 1);
}

template <typename ShouldAlign>
std::vector<std::size_t> alignSignsToBarLines(session::Section& section, const theory::Meter& songMeter,
                                              const ShouldAlign& shouldAlign)
{
    std::vector<std::size_t> addedRests;
    if (!section.repeat)
    {
        return addedRests;
    }
    const auto meter = session::sectionMeter(section, songMeter);
    for (std::size_t sign = 0; sign < signCount(*section.repeat); ++sign)
    {
        const auto index = indexAtSign(*section.repeat, sign);
        if (!shouldAlign(sign) || isBarLineAt(section, meter, index))
        {
            continue;
        }
        if (const auto rest = addRestUpToBarLine(section, meter, index))
        {
            addedRests.push_back(*rest);
        }
    }
    return addedRests;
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
    const auto validEnding = [&repeat](const Ending& ending)
    { return ending.slotCount >= 1 && validPasses(repeat, ending.passes); };
    return validPassCount(repeat.passCount) && repeat.bodySlotCount >= 1 &&
           std::ranges::all_of(repeat.endings, validEnding) && passesAreDisjoint(repeat) && repeat.end() <= slotCount;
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

void toggleRepeat(session::Section& section, const theory::Meter& songMeter,
                  const std::span<const std::size_t> selected)
{
    if (section.repeat)
    {
        removeRepeat(section);
        return;
    }
    const auto bars = wholeBarsAround(section, songMeter, selectionRange(section, selected));
    wrapInRepeat(section, bars.first, bars.count, kMinPassCount);
    alignRepeatToBarLines(section, songMeter);
}

void alignRepeatToBarLines(session::Section& section, const theory::Meter& songMeter)
{
    alignSignsToBarLines(section, songMeter, [](std::size_t) { return true; });
}

std::vector<std::size_t> alignMovedSignsToBarLines(session::Section& section, const session::Section& before,
                                                   const theory::Meter& songMeter)
{
    const auto meter = session::sectionMeter(section, songMeter);
    const auto wasNewOrOnBarLine = [&before, &meter](const std::size_t sign)
    {
        return !before.repeat || sign >= signCount(*before.repeat) ||
               isBarLineAt(before, meter, indexAtSign(*before.repeat, sign));
    };
    return alignSignsToBarLines(section, songMeter, wasNewOrOnBarLine);
}

void setPassCount(session::Section& section, const std::int32_t passCount)
{
    if (!section.repeat || !validPassCount(passCount))
    {
        return;
    }
    if (passCount > section.repeat->passCount)
    {
        raisePassCount(*section.repeat, passCount);
    }
    else if (passCount < section.repeat->passCount)
    {
        lowerPassCount(section, passCount);
    }
}

void markEnding(session::Section& section, const std::size_t startSlot, const std::size_t slotCount,
                std::set<std::int32_t> passes)
{
    if (!section.repeat || slotCount == 0 || !validPasses(*section.repeat, passes))
    {
        return;
    }
    auto& repeat = *section.repeat;
    Ending ending{.slotCount = slotCount, .passes = std::move(passes)};
    if (startSlot + slotCount == repeat.bodyEnd() && slotCount < repeat.bodySlotCount)
    {
        repeat.bodySlotCount -= slotCount;
        repeat.endings.insert(repeat.endings.begin(), std::move(ending));
        removePassesFromOtherEndings(section, 0);
    }
    else if (startSlot == repeat.end() && startSlot + slotCount <= section.slots.size())
    {
        repeat.endings.push_back(std::move(ending));
        removePassesFromOtherEndings(section, repeat.endings.size() - 1);
    }
}

void setEndingPasses(session::Section& section, const std::size_t ending, std::set<std::int32_t> passes)
{
    if (!hasEnding(section, ending) || !validPasses(*section.repeat, passes))
    {
        return;
    }
    section.repeat->endings[ending].passes = std::move(passes);
    removePassesFromOtherEndings(section, ending);
}

void removeEnding(session::Section& section, const std::size_t ending)
{
    if (!hasEnding(section, ending))
    {
        return;
    }
    removeEndingUnchecked(section, ending);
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
    if (!section.repeat || endSlot <= section.repeat->startSlot || endSlot > section.slots.size() ||
        endSlot == section.repeat->bodyEnd())
    {
        return;
    }
    auto& repeat = *section.repeat;
    repeat.bodySlotCount = endSlot - repeat.startSlot;
    repeat.endings.clear();
}

void moveEndingEnd(session::Section& section, const std::size_t ending, const std::size_t endSlot)
{
    if (!hasEnding(section, ending))
    {
        return;
    }
    auto& repeat = *section.repeat;
    const std::size_t start = repeat.endingStart(ending);
    const bool lastEnding = ending + 1 == repeat.endings.size();
    if (const std::size_t lastEndSlot = lastEnding ? section.slots.size() : repeat.endingEnd(ending + 1) - 1;
        endSlot <= start || endSlot > lastEndSlot)
    {
        return;
    }
    if (!lastEnding)
    {
        repeat.endings[ending + 1].slotCount = repeat.endingEnd(ending + 1) - endSlot;
    }
    repeat.endings[ending].slotCount = endSlot - start;
}

} // namespace guitarcomposer::progression
