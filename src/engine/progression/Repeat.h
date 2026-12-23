// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/Slots.h"
#include "engine/session/Section.h"
#include "engine/theory/time/Meter.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <span>
#include <vector>

namespace guitarcomposer::progression
{

bool isValidRepeat(const Repeat& repeat, std::size_t slotCount);

void wrapInRepeat(session::Section& section, std::size_t startSlot, std::size_t slotCount, std::int32_t passCount);
void removeRepeat(session::Section& section);
bool isBarLineAt(const session::Section& section, const theory::Meter& meter, std::size_t index);
/// Widens \p range out to the nearest bar lines no chord crosses, or to the section's ends.
SlotRange wholeBarsAround(const session::Section& section, const theory::Meter& songMeter, SlotRange range);

/// \p selected holds slot indices sorted ascending. No selection stands for the whole section.
SlotRange selectionRange(const session::Section& section, std::span<const std::size_t> selected);
bool canChangeRepeat(const session::Section& section);
/// \p selected holds slot indices sorted ascending. An empty selection repeats the whole section.
/// A new repeat that would end inside a bar gets a rest up to the next bar line.
/// Returns false and changes nothing when the rests don't fit in the section.
bool toggleRepeat(session::Section& section, const theory::Meter& songMeter, std::span<const std::size_t> selected);
/// A sign that the edit from \p before added or moved off a bar line gets a rest up to the next one.
/// Returns the slots of the rests it added, in ascending order.
/// On failure \p section still holds the edit without the rests.
std::optional<std::vector<std::size_t>>
alignMovedSignsToBarLines(session::Section& section, const session::Section& before, const theory::Meter& songMeter);
void setPassCount(session::Section& section, std::int32_t passCount);

void markEnding(session::Section& section, std::size_t startSlot, std::size_t slotCount, std::set<std::int32_t> passes);
void setEndingPasses(session::Section& section, std::size_t ending, std::set<std::int32_t> passes);
void removeEnding(session::Section& section, std::size_t ending);

bool canMoveRepeatStart(const session::Section& section, const theory::Meter& songMeter, std::size_t firstSlot);
bool canMoveRepeatEnd(const session::Section& section, const theory::Meter& songMeter, std::size_t endSlot);
void moveRepeatStart(session::Section& section, std::size_t firstSlot);
void moveRepeatEnd(session::Section& section, std::size_t endSlot);
void moveEndingEnd(session::Section& section, std::size_t ending, std::size_t endSlot);

} // namespace guitarcomposer::progression
