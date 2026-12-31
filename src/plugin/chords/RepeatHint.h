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
inline constexpr auto kRepeatStartLabel = "Repeat start";
inline constexpr auto kRepeatEndLabel = "Repeat end";

struct EndingLabels
{
    std::string first;
    std::string last;

    bool operator==(const EndingLabels&) const = default;
};

EndingLabels endingLabels(std::int32_t passCount);

/// \p selected is sorted ascending. \p slotTexts has one entry per slot.
std::string repeatHint(const session::Section& section, const theory::Meter& songMeter,
                       std::span<const std::size_t> selected, std::span<const SlotText> slotTexts, bool playing);

/// Give \p passCount only when a click opens the repeat count.
std::string repeatSignHint(bool playing, std::optional<std::int32_t> passCount);

std::optional<std::string> barErrorHint(const session::Section& section, const theory::Meter& songMeter, SignKind kind);

std::optional<std::string> heldEndSignHint(const session::Section& section, const session::Section& sectionAfterMove,
                                           const theory::Meter& songMeter);

/// \p action starts the text, like "Drop it to add it".
/// \p moved are the dragged slots of a move, sorted ascending.
std::optional<std::string> repeatDropHint(const session::Section& section, std::span<const SlotText> slotTexts,
                                          RowDrop drop, std::string_view action, std::span<const std::size_t> moved);

} // namespace guitarcomposer::plugin
