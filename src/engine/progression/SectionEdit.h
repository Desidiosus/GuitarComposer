// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/Chord.h"
#include "engine/progression/ChordSlot.h"
#include "engine/session/Section.h"
#include "engine/theory/time/Meter.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <variant>

namespace guitarcomposer::progression
{

struct InsertBar
{
    std::size_t index = 0;
    std::optional<Chord> chord{};
    SegmentSource segmentSource = SegmentSource::NextSlot;
};

struct ReplaceChord
{
    std::size_t index = 0;
    std::optional<Chord> chord{};
};

using SectionEdit = std::variant<InsertBar, ReplaceChord>;

enum class EditOutcome : std::uint8_t
{
    Changed,
    Unchanged,
    Rejected
};

struct EditResult
{
    EditOutcome outcome = EditOutcome::Unchanged;
    /// The original section unless the outcome is EditOutcome::Changed.
    session::Section section{};
};

/// \p songMeter counts from the section's start.
[[nodiscard]] EditResult applyEdit(const session::Section& section, const SectionEdit& edit,
                                   const theory::Meter& songMeter);
EditOutcome applyEditInPlace(session::Section& section, const SectionEdit& edit, const theory::Meter& songMeter);
[[nodiscard]] bool canInsertBar(const session::Section& section, std::size_t index, const theory::Meter& songMeter);

} // namespace guitarcomposer::progression
