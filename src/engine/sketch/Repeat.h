// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Section.h"

#include <cstddef>
#include <set>

namespace guitarcomposer::sketch
{

void wrapInRepeat(Section& section, std::size_t startSlot, std::size_t slotCount, int passCount);
void removeRepeat(Section& section);
void setPassCount(Section& section, int passCount);

void markEnding(Section& section, std::size_t startSlot, std::size_t slotCount, std::set<int> passes);
void setEndingPasses(Section& section, std::size_t ending, std::set<int> passes);
void removeEnding(Section& section, std::size_t ending);

void moveRepeatStart(Section& section, std::size_t boundarySlot);
void moveRepeatEnd(Section& section, std::size_t boundarySlot);
void moveEndingEnd(Section& section, std::size_t ending, std::size_t boundarySlot);

} // namespace guitarcomposer::sketch
