// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/ChordSlot.h"

#include <cstddef>

namespace guitarcomposer::progression
{

std::size_t Repeat::bodyEnd() const
{
    return startSlot + bodySlotCount;
}

std::size_t Repeat::end() const
{
    return bodyEnd() + firstEndingSlotCount;
}

bool Repeat::hasEndings() const
{
    return firstEndingSlotCount > 0;
}

} // namespace guitarcomposer::progression
