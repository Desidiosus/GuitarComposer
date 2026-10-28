// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Repeat.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>

namespace guitarcomposer::sketch
{
namespace
{

bool hasEnding(const Section& section, const std::size_t ending)
{
    return section.repeat && ending < section.repeat->endings.size();
}

bool validPasses(const Repeat& repeat, const std::set<int>& passes)
{
    return !passes.empty() && *passes.begin() >= 1 && *passes.rbegin() <= repeat.passCount;
}

void releaseEnding(Section& section, const std::size_t ending)
{
    auto& repeat = *section.repeat;
    const auto slots = section.slots.begin();
    const auto start = static_cast<std::ptrdiff_t>(repeat.endingStart(ending));
    const auto count = static_cast<std::ptrdiff_t>(repeat.endings[ending].slotCount);
    std::rotate(slots + start, slots + start + count, slots + static_cast<std::ptrdiff_t>(repeat.end()));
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
            for (const int pass : endings[claimer].passes)
            {
                endings[ending].passes.erase(pass);
            }
        }
    }
    releaseEmptyEndings(section);
}

} // namespace

void wrapInRepeat(Section& section, const std::size_t startSlot, const std::size_t slotCount,
                  const int passCount)
{
    if (section.repeat || slotCount == 0 || startSlot + slotCount > section.slots.size())
    {
        return;
    }
    if (passCount < kMinPassCount || passCount > kMaxPassCount)
    {
        return;
    }
    section.repeat = Repeat{.startSlot = startSlot, .bodySlotCount = slotCount, .passCount = passCount};
}

void removeRepeat(Section& section)
{
    section.repeat.reset();
}

void markEnding(Section& section, const std::size_t startSlot, const std::size_t slotCount,
                std::set<int> passes)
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

void setEndingPasses(Section& section, const std::size_t ending, std::set<int> passes)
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

} // namespace guitarcomposer::sketch
