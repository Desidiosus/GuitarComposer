// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/session/Section.h"
#include "engine/theory/time/Meter.h"
#include "plugin/chords/ChordRowLayout.h"
#include "plugin/chords/ChordText.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace guitarcomposer::plugin
{

inline constexpr auto kRepeatLabel = "Repeat";

/// \p selected is sorted ascending. \p slotTexts has one entry per slot.
std::string repeatHint(const session::Section& section, const theory::Meter& songMeter,
                       std::span<const std::size_t> selected, std::span<const SlotText> slotTexts, bool playing);

std::string repeatCountHint(std::int32_t passCount, bool playing);

/// \p action starts the text, like "Drop it to add it".
/// \p moved are the dragged slots of a move, sorted ascending.
std::optional<std::string> repeatDropHint(const session::Section& section, std::span<const SlotText> slotTexts,
                                          RowDrop drop, std::string_view action, std::span<const std::size_t> moved);

} // namespace guitarcomposer::plugin
