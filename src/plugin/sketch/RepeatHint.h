// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Section.h"
#include "engine/theory/time/Meter.h"
#include "plugin/sketch/ChordRowLayout.h"
#include "plugin/sketch/ChordText.h"

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace guitarcomposer::plugin
{

/// \p selected is sorted ascending. \p slotTexts has one entry per slot.
std::string repeatHint(const sketch::Section& section, const theory::Meter& songMeter,
                       std::span<const std::size_t> selected, std::span<const SlotText> slotTexts, bool playing);

/// \p action starts the text, like "Drop it to add it".
/// \p moved are the dragged slots of a move, sorted ascending.
std::optional<std::string> repeatDropHint(const sketch::Section& section, std::span<const SlotText> slotTexts,
                                          RowDrop drop, std::string_view action, std::span<const std::size_t> moved);

} // namespace guitarcomposer::plugin
