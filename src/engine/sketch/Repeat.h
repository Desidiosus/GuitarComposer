// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Section.h"
#include "engine/theory/time/Meter.h"

#include <cstddef>
#include <cstdint>
#include <set>
#include <span>
#include <vector>

namespace guitarcomposer::sketch
{

bool isValidRepeat(const Repeat& repeat, std::size_t slotCount);

void wrapInRepeat(Section& section, std::size_t startSlot, std::size_t slotCount, std::int32_t passCount);
void removeRepeat(Section& section);
bool isBarLineAt(const Section& section, const theory::Meter& meter, std::size_t index);
/// Widens \p range out to the nearest bar lines no chord crosses, or to the section's ends.
SlotRange wholeBarsAround(const Section& section, const theory::Meter& songMeter, SlotRange range);

enum class RepeatAction : std::uint8_t
{
    Add,
    Move,
    Remove
};

/// \p selected holds slot indices sorted ascending. No selection stands for the whole section.
SlotRange selectionRange(const Section& section, std::span<const std::size_t> selected);
bool canChangeRepeat(const Section& section);
/// With a repeat, a selection with a chord outside it moves the repeat. Any other selection removes it.
RepeatAction repeatActionFor(const Section& section, std::span<const std::size_t> selected);
/// A moved repeat keeps its pass count and loses its endings.
/// \p selected holds slot indices sorted ascending. With no repeat yet, an empty selection repeats the whole section.
void applyRepeatAction(Section& section, const theory::Meter& songMeter, std::span<const std::size_t> selected);
/// Adds a rest before each sign inside a bar, up to the next bar line. The start sign's rest goes outside the repeat.
void alignRepeatToBarLines(Section& section, const theory::Meter& songMeter);
/// Adds a rest before each sign the edit from \p before moved inside a bar, up to the next bar line.
/// The start sign's rest goes outside the repeat.
/// A sign that was already inside a bar in \p before gets no rest.
/// Returns the slots of the rests it added, in ascending order.
std::vector<std::size_t> alignMovedSignsToBarLines(Section& section, const Section& before,
                                                   const theory::Meter& songMeter);
void setPassCount(Section& section, std::int32_t passCount);

void markEnding(Section& section, std::size_t startSlot, std::size_t slotCount, std::set<std::int32_t> passes);
void setEndingPasses(Section& section, std::size_t ending, std::set<std::int32_t> passes);
void removeEnding(Section& section, std::size_t ending);

void moveRepeatStart(Section& section, std::size_t firstSlot);
void moveRepeatEnd(Section& section, std::size_t endSlot);
void moveEndingEnd(Section& section, std::size_t ending, std::size_t endSlot);

} // namespace guitarcomposer::sketch
