// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/Slots.h"
#include "engine/session/Section.h"
#include "engine/theory/time/Meter.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace guitarcomposer::progression
{

bool isValidRepeat(const Repeat& repeat, std::size_t slotCount);

void wrapInRepeat(session::Section& section, std::size_t startSlot, std::size_t slotCount, std::int32_t passCount);
void removeRepeat(session::Section& section);
bool isBarLineAt(const session::Section& section, const theory::Meter& meter, std::size_t index);
std::int32_t barNumberAt(const session::Section& section, const theory::Meter& meter, std::size_t index);
std::optional<std::int32_t> enclosingBarNumberAt(const session::Section& section, const theory::Meter& meter,
                                                 std::size_t index);
/// Widens \p range out to the nearest bar lines no chord crosses, or to the section's ends.
SlotRange wholeBarsAround(const session::Section& section, const theory::Meter& songMeter, SlotRange range);

/// \p selected holds slot indices sorted ascending. No selection stands for the whole section.
SlotRange selectionRange(const session::Section& section, std::span<const std::size_t> selected);
bool canChangeRepeat(const session::Section& section);
/// \p selected holds slot indices sorted ascending. An empty selection repeats the whole section.
void toggleRepeat(session::Section& section, const theory::Meter& songMeter, std::span<const std::size_t> selected);
void setPassCount(session::Section& section, std::int32_t passCount);

bool canAddEndingsAt(const session::Section& section, const theory::Meter& songMeter, std::size_t firstSelected);
/// The first ending starts at the bar line at or before \p firstSelected and ends at the end sign.
void addEndingsAt(session::Section& section, const theory::Meter& songMeter, std::size_t firstSelected);
/// The first ending's slots stay in the repeat.
void removeEndings(session::Section& section);
/// \p section must have endings.
std::int32_t firstEndingBarCount(const session::Section& section, const theory::Meter& meter);

bool canMoveRepeatStart(const session::Section& section, const theory::Meter& songMeter, std::size_t firstSlot);
bool canMoveRepeatEnd(const session::Section& section, const theory::Meter& songMeter, std::size_t endSlot);
void moveRepeatStart(session::Section& section, std::size_t firstSlot);
void moveRepeatEnd(session::Section& section, std::size_t endSlot);
bool movingRepeatEndRemovesEndings(const session::Section& section, std::size_t endSlot);

} // namespace guitarcomposer::progression
