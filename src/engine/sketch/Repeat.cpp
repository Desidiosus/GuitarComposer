// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Repeat.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
#include <utility>
#include <vector>

namespace guitarcomposer::sketch
{
namespace
{

bool validPassCount(const std::int32_t passCount)
{
    return passCount >= kMinPassCount && passCount <= kMaxPassCount;
}

bool hasEnding(const Section& section, const std::size_t ending)
{
    return section.repeat && ending < section.repeat->endings.size();
}

bool validPasses(const Repeat& repeat, const std::set<std::int32_t>& passes)
{
    return !passes.empty() && *passes.begin() >= 1 && *passes.rbegin() <= repeat.passCount;
}

void releaseEnding(Section& section, const std::size_t ending)
{
    auto& repeat = *section.repeat;
    const auto slots = section.slots.begin();
    const auto start = static_cast<std::ptrdiff_t>(repeat.endingStart(ending));
    const auto count = static_cast<std::ptrdiff_t>(repeat.endings[ending].slotCount);
    auto released = std::vector(std::make_move_iterator(slots + start), std::make_move_iterator(slots + start + count));
    section.slots.erase(slots + start, slots + start + count);
    const auto releasedStart = section.slots.begin() + static_cast<std::ptrdiff_t>(repeat.end()) - count;
    section.slots.insert(releasedStart, std::make_move_iterator(released.begin()),
                         std::make_move_iterator(released.end()));
    repeat.endings.erase(repeat.endings.begin() + static_cast<std::ptrdiff_t>(ending));
}

void releaseEmptyEndings(Section& section)
{
    const auto& endings = section.repeat->endings;
    for (std::size_t ending = endings.size(); ending-- > 0;)
    {
        if (endings[ending].passes.empty())
        {
            releaseEnding(section, ending);
        }
    }
}

void claimPasses(Section& section, const std::size_t claimer)
{
    auto& endings = section.repeat->endings;
    for (std::size_t ending = 0; ending < endings.size(); ++ending)
    {
        if (ending != claimer)
        {
            for (const std::int32_t pass : endings[claimer].passes)
            {
                endings[ending].passes.erase(pass);
            }
        }
    }
    releaseEmptyEndings(section);
}

std::optional<std::int32_t> lowestFreePass(const Repeat& repeat)
{
    for (std::int32_t pass = 1; pass <= repeat.passCount; ++pass)
    {
        if (!repeat.endingHolding(pass))
        {
            return pass;
        }
    }
    return std::nullopt;
}

void stepUp(Repeat& repeat, const std::int32_t passCount)
{
    const std::int32_t oldFinal = repeat.passCount;
    const auto finalEnding = repeat.endingHolding(oldFinal);
    const auto middleEnding = repeat.endingHolding(oldFinal - 1);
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

void stepDown(Section& section, const std::int32_t passCount)
{
    auto& repeat = *section.repeat;
    const bool finalHadEnding = repeat.endingHolding(repeat.passCount).has_value();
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
    releaseEmptyEndings(section);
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

} // namespace

bool fitsSection(const Repeat& repeat, const std::size_t slotCount)
{
    const auto validEnding = [&repeat](const Ending& ending)
    { return ending.slotCount >= 1 && validPasses(repeat, ending.passes); };
    return validPassCount(repeat.passCount) && repeat.bodySlotCount >= 1 &&
           std::ranges::all_of(repeat.endings, validEnding) && passesAreDisjoint(repeat) && repeat.end() <= slotCount;
}

void wrapInRepeat(Section& section, const std::size_t startSlot, const std::size_t slotCount,
                  const std::int32_t passCount)
{
    if (section.repeat || slotCount == 0 || startSlot + slotCount > section.slots.size() || !validPassCount(passCount))
    {
        return;
    }
    section.repeat = Repeat{.startSlot = startSlot, .bodySlotCount = slotCount, .passCount = passCount};
}

void removeRepeat(Section& section)
{
    section.repeat.reset();
}

void setPassCount(Section& section, const std::int32_t passCount)
{
    if (!section.repeat || !validPassCount(passCount))
    {
        return;
    }
    if (passCount > section.repeat->passCount)
    {
        stepUp(*section.repeat, passCount);
    }
    else if (passCount < section.repeat->passCount)
    {
        stepDown(section, passCount);
    }
}

void markEnding(Section& section, const std::size_t startSlot, const std::size_t slotCount,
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
        claimPasses(section, 0);
    }
    else if (startSlot == repeat.end() && startSlot + slotCount <= section.slots.size())
    {
        repeat.endings.push_back(std::move(ending));
        claimPasses(section, repeat.endings.size() - 1);
    }
}

void setEndingPasses(Section& section, const std::size_t ending, std::set<std::int32_t> passes)
{
    if (!hasEnding(section, ending) || !validPasses(*section.repeat, passes))
    {
        return;
    }
    section.repeat->endings[ending].passes = std::move(passes);
    claimPasses(section, ending);
}

void removeEnding(Section& section, const std::size_t ending)
{
    if (!hasEnding(section, ending))
    {
        return;
    }
    releaseEnding(section, ending);
}

void moveRepeatStart(Section& section, const std::size_t boundarySlot)
{
    if (!section.repeat || boundarySlot >= section.repeat->bodyEnd())
    {
        return;
    }
    auto& repeat = *section.repeat;
    repeat.bodySlotCount = repeat.bodyEnd() - boundarySlot;
    repeat.startSlot = boundarySlot;
}

void moveRepeatEnd(Section& section, const std::size_t boundarySlot)
{
    if (!section.repeat || boundarySlot <= section.repeat->startSlot || boundarySlot > section.slots.size() ||
        boundarySlot == section.repeat->bodyEnd())
    {
        return;
    }
    auto& repeat = *section.repeat;
    repeat.bodySlotCount = boundarySlot - repeat.startSlot;
    repeat.endings.clear();
}

void moveEndingEnd(Section& section, const std::size_t ending, const std::size_t boundarySlot)
{
    if (!hasEnding(section, ending))
    {
        return;
    }
    auto& repeat = *section.repeat;
    const std::size_t start = repeat.endingStart(ending);
    const bool lastEnding = ending + 1 == repeat.endings.size();
    if (const std::size_t lastBoundarySlot = lastEnding ? section.slots.size() : repeat.endingEnd(ending + 1) - 1;
        boundarySlot <= start || boundarySlot > lastBoundarySlot)
    {
        return;
    }
    if (!lastEnding)
    {
        repeat.endings[ending + 1].slotCount = repeat.endingEnd(ending + 1) - boundarySlot;
    }
    repeat.endings[ending].slotCount = boundarySlot - start;
}

} // namespace guitarcomposer::sketch
