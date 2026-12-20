// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "engine/sketch/Section.h"

#include <cstddef>
#include <cstdint>
#include <set>
#include <span>
#include <vector>

namespace guitarcomposer::sketch
{

bool fitsSection(const Repeat& repeat, std::size_t slotCount);

void wrapInRepeat(Section& section, std::size_t startSlot, std::size_t slotCount, std::int32_t passCount);
void removeRepeat(Section& section);
bool isBarLineBoundary(const Section& section, const analysis::Meter& meter, std::size_t boundary);
/// Widens \p range out to the nearest bar lines no chord crosses, or to the section's ends.
SlotRange wholeBarsAround(const Section& section, const analysis::Meter& songMeter, SlotRange range);

enum class RepeatPress : std::uint8_t
{
    Add,
    Move,
    Remove
};

/// \p selected holds slot indices sorted ascending. No selection stands for the whole section.
SlotRange selectionSpan(const Section& section, std::span<const std::size_t> selected);
bool canPressRepeat(const Section& section);
/// With a repeat, a selection that reaches outside it moves the repeat. Any other selection removes it.
RepeatPress repeatPressFor(const Section& section, std::span<const std::size_t> selected);
/// A moved repeat keeps its pass count and loses its endings.
/// \p selected holds slot indices sorted ascending. With no repeat yet, an empty selection repeats the whole section.
void pressRepeat(Section& section, const analysis::Meter& songMeter, std::span<const std::size_t> selected);
/// Adds a rest before each sign inside a bar, up to the next bar line. The start sign's rest goes outside the repeat.
void keepRepeatOnBarLines(Section& section, const analysis::Meter& songMeter);
/// Adds a rest before each sign the edit from \p before moved inside a bar, up to the next bar line.
/// The start sign's rest goes outside the repeat.
/// A sign that was already inside a bar in \p before gets no rest.
/// Returns the slots of the rests it added, in ascending order.
std::vector<std::size_t> keepMovedSignsOnBarLines(Section& section, const Section& before,
                                                  const analysis::Meter& songMeter);
void setPassCount(Section& section, std::int32_t passCount);

void markEnding(Section& section, std::size_t startSlot, std::size_t slotCount, std::set<std::int32_t> passes);
void setEndingPasses(Section& section, std::size_t ending, std::set<std::int32_t> passes);
void removeEnding(Section& section, std::size_t ending);

void moveRepeatStart(Section& section, std::size_t boundarySlot);
void moveRepeatEnd(Section& section, std::size_t boundarySlot);
void moveEndingEnd(Section& section, std::size_t ending, std::size_t boundarySlot);

} // namespace guitarcomposer::sketch
