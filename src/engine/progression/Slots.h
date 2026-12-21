// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/ChordSlot.h"
#include "engine/session/Section.h"
#include "engine/theory/time/Meter.h"

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace guitarcomposer::progression
{

/// \p songMeter counts from the section's start.
double barLengthBeatsAt(const session::Section& section, std::size_t index, const theory::Meter& songMeter);
bool isValidSlotLength(double lengthBeats);
/// \p songMeter counts from the section's start.
double maxLengthInBeats(const session::Section& section, const theory::Meter& songMeter);
double beatsLeft(const session::Section& section, const theory::Meter& songMeter);
bool isFull(const session::Section& section, const theory::Meter& songMeter);
bool isPastMaxLength(const session::Section& section, const theory::Meter& songMeter);
/// Zero or negative \p beats always fit, even when the section is already too long.
bool canLengthenBy(const session::Section& section, double beats, const theory::Meter& songMeter);
bool canInsertBar(const session::Section& section, std::size_t index, const theory::Meter& songMeter);
std::size_t slotCountWithin(std::span<const ChordSlot> slots, double maxBeats);
bool isRestAt(const session::Section& section, std::size_t index);
bool removingLeavesRest(const session::Section& section, std::size_t index);
std::size_t indexAfterRemoving(const session::Section& section, std::size_t from, std::size_t index);
/// \p erased is sorted ascending.
std::size_t indexAfterErasing(std::size_t index, std::span<const std::size_t> erased);
/// \p target is counted before \p movedSlots are removed. \p movedSlots is sorted ascending.
/// The result is counted after \p movedSlots are removed.
/// An insert there ends up in the same segment as \p target.
InsertPoint insertPointForMove(const session::Section& section, std::span<const std::size_t> movedSlots,
                               InsertPoint target);

bool insertChord(session::Section& section, std::size_t index, Chord chord, const theory::Meter& songMeter,
                 SegmentSource segmentSource = SegmentSource::NextSlot);
bool insertRest(session::Section& section, std::size_t index, const theory::Meter& songMeter,
                SegmentSource segmentSource = SegmentSource::NextSlot);
/// Returns how many slots went in. The ones that don't fit are left out from the end.
std::size_t insertSlots(session::Section& section, std::size_t index, std::span<const ChordSlot> slots,
                        const theory::Meter& songMeter, SegmentSource segmentSource = SegmentSource::NextSlot);
/// Doesn't check that \p slot fits in the section.
bool insertSlotUnchecked(session::Section& section, std::size_t index, ChordSlot slot, SegmentSource segmentSource);
void deleteSlot(session::Section& section, std::size_t index);

struct SlotRange
{
    std::size_t first = 0;
    std::size_t count = 0;

    [[nodiscard]] std::size_t end() const { return first + count; }
    [[nodiscard]] bool contains(const std::size_t slot) const { return slot >= first && slot < end(); }

    bool operator==(const SlotRange&) const = default;
};

/// \p after is the last selected slot.
SlotRange pasteSlots(session::Section& section, std::optional<std::size_t> after, std::span<const ChordSlot> slots,
                     const theory::Meter& songMeter);

// The functions below take slot indices sorted ascending without duplicates. Out-of-range indices are ignored.
std::vector<ChordSlot> slotsAt(const session::Section& section, std::span<const std::size_t> indices);
void deleteSlots(session::Section& section, std::span<const std::size_t> indices);
/// Leaves rests of the same lengths. Cut slots at the end of the section after the repeat are removed.
void cutSlots(session::Section& section, std::span<const std::size_t> indices);
bool canMultiplySlotLengths(const session::Section& section, std::span<const std::size_t> indices, double factor,
                            double shortestBeats, const theory::Meter& songMeter);
void multiplySlotLengths(session::Section& section, std::span<const std::size_t> indices, double factor);
/// \p to is an index counted before the move. Returns where the first slot ends up.
std::optional<std::size_t> moveSlots(session::Section& section, std::span<const std::size_t> from, std::size_t to,
                                     const theory::Meter& songMeter,
                                     SegmentSource segmentSource = SegmentSource::NextSlot);
/// The result is sorted ascending. The other slots of \p from leave a rest behind.
std::vector<std::size_t> slotsErasedByMove(const session::Section& section, std::span<const std::size_t> from);
/// A move adds a slot for each rest it leaves behind.
bool canInsertSlotsFrom(const session::Section& section, std::span<const std::size_t> from, bool copying,
                        const theory::Meter& songMeter);
/// \p to is an index counted before the copy. Returns where the first copy ends up.
std::optional<std::size_t> copySlots(session::Section& section, std::span<const std::size_t> from, std::size_t to,
                                     const theory::Meter& songMeter,
                                     SegmentSource segmentSource = SegmentSource::NextSlot);

bool moveSlot(session::Section& section, std::size_t from, std::size_t to, const theory::Meter& songMeter,
              SegmentSource segmentSource = SegmentSource::NextSlot);
/// \p to is the index the copy goes before, counted before the copy is made.
bool copySlot(session::Section& section, std::size_t from, std::size_t to, const theory::Meter& songMeter,
              SegmentSource segmentSource = SegmentSource::NextSlot);
/// Returns where \p replaced ends up.
std::optional<std::size_t> moveSlotOnto(session::Section& section, std::size_t from, std::size_t replaced);
bool copySlotOnto(session::Section& section, std::size_t from, std::size_t replaced);
bool replaceChord(session::Section& section, std::size_t index, std::optional<Chord> chord);
void resizeSlot(session::Section& section, std::size_t index, double lengthBeats, double gridStepBeats,
                const theory::Meter& songMeter);
void moveSlotStart(session::Section& section, std::size_t index, double startBeats, double gridStepBeats);

} // namespace guitarcomposer::progression
