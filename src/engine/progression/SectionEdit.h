// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/Chord.h"
#include "engine/progression/ChordSlot.h"
#include "engine/progression/Slots.h"
#include "engine/session/Section.h"
#include "engine/theory/time/Meter.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <variant>
#include <vector>

namespace guitarcomposer::progression
{

struct InsertBar
{
    std::size_t index = 0;
    std::optional<Chord> chord{};
    SegmentSource segmentSource = SegmentSource::NextSlot;
};

/// Inserts one bar for each chord. The last chords are left out if they don't fit.
struct InsertChords
{
    std::vector<Chord> chords{};
    InsertPoint target{};
};

/// The last slots are left out if they don't fit.
struct InsertSlots
{
    std::vector<ChordSlot> slots{};
    InsertPoint target{};
};

struct ReplaceChord
{
    std::size_t index = 0;
    std::optional<Chord> chord{};
};

struct RemoveRepeat
{
};

struct AddEndings
{
    /// The first ending starts at the bar line at or before this slot.
    std::size_t firstSelected = 0;
};

/// The first ending's slots stay in the repeat.
struct RemoveEndings
{
};

struct MoveRepeatStart
{
    std::size_t index = 0;
};

/// Moving the end sign to the first ending's start or further left removes the endings.
struct MoveRepeatEnd
{
    std::size_t index = 0;
};

struct SetPassCount
{
    std::int32_t passCount = kMinPassCount;
};

/// The slot's end stays in place. The previous slot gets longer or shorter to match.
struct MoveSlotStart
{
    std::size_t index = 0;
    double startBeats = 0.0;
    double gridStepBeats = 0.0;
};

struct MoveSlotOnto
{
    std::size_t index = 0;
    std::size_t replacedIndex = 0;
};

struct CopySlotOnto
{
    std::size_t index = 0;
    std::size_t replacedIndex = 0;
};

/// Repeats the whole bars around the slots.
struct AddRepeat
{
    /// Sorted ascending. An empty list repeats the whole section.
    std::vector<std::size_t> indices{};
};

// The edits below take slot indices sorted ascending without duplicates. Out-of-range indices are ignored.

struct DeleteSlots
{
    std::vector<std::size_t> indices{};
};

/// Leaves rests of the same lengths. Cut slots at the end of the section after the repeat are removed.
struct CutSlots
{
    std::vector<std::size_t> indices{};
};

struct MultiplySlotLengths
{
    std::vector<std::size_t> indices{};
    double factor = 1.0;
    double minSlotBeats = 0.0;
};

/// Every slot in ResizeSlots::indices gets longer or shorter by the same number of beats.
struct ResizeSlots
{
    /// Must contain ResizeSlots::draggedIndex.
    std::vector<std::size_t> indices{};
    std::size_t draggedIndex = 0;
    /// Where the dragged slot's end is dragged to, before the other slots change.
    double endBeats = 0.0;
    double gridStepBeats = 0.0;
};

struct MoveSlots
{
    std::vector<std::size_t> indices{};
    /// InsertPoint::index is counted before the moved slots are removed.
    InsertPoint target{};
};

struct CopySlots
{
    std::vector<std::size_t> indices{};
    InsertPoint target{};
};

using SectionEdit =
    std::variant<InsertBar, InsertChords, InsertSlots, ReplaceChord, DeleteSlots, CutSlots, MultiplySlotLengths,
                 ResizeSlots, MoveSlotStart, MoveSlots, CopySlots, MoveSlotOnto, CopySlotOnto, AddRepeat, RemoveRepeat,
                 AddEndings, RemoveEndings, MoveRepeatStart, MoveRepeatEnd, SetPassCount>;

enum class EditOutcome : std::uint8_t
{
    Changed,
    Unchanged,
    Rejected
};

/// A replaced slot counts as erased, and the slot that takes its place counts as inserted.
struct SlotChanges
{
    /// Sorted ascending and counted before the edit
    std::vector<std::size_t> erasedSlots{};
    /// Counted after the edit
    SlotRange insertedSlots{};
    std::size_t leftOutCount = 0;

    [[nodiscard]] std::optional<std::size_t> indexAfterEdit(std::size_t slot) const;
};

struct EditResult
{
    EditOutcome outcome = EditOutcome::Unchanged;
    /// The original section unless the outcome is EditOutcome::Changed.
    session::Section section{};
    SlotChanges changes{};
};

/// \p songMeter counts from the section's start.
[[nodiscard]] EditResult applyEdit(const session::Section& section, const SectionEdit& edit,
                                   const theory::Meter& songMeter);
EditOutcome applyEditInPlace(session::Section& section, const SectionEdit& edit, const theory::Meter& songMeter);
void copySlotLengths(const session::Section& source, session::Section& target);
/// Changes only the slot lengths of \p section.
void applyResize(session::Section& section, const session::Section& sectionBeforeResize, const SectionEdit& edit,
                 const theory::Meter& songMeter);
[[nodiscard]] bool canAddEndings(const session::Section& section, std::size_t firstSelected,
                                 const theory::Meter& songMeter);
[[nodiscard]] bool canInsertBar(const session::Section& section, std::size_t index, const theory::Meter& songMeter);

} // namespace guitarcomposer::progression
