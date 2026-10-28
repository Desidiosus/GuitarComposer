// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Repeat.h"

#include <cstddef>
#include <optional>
#include <utility>

namespace guitarcomposer::sketch
{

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

} // namespace guitarcomposer::sketch
