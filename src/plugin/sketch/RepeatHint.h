// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "engine/sketch/Section.h"
#include "plugin/sketch/ChordText.h"

#include <cstddef>
#include <span>
#include <string>

namespace guitarcomposer::plugin
{

/// \p selected is sorted ascending. \p slotTexts has one entry per slot.
std::string repeatHint(const sketch::Section& section, const analysis::Meter& songMeter,
                       std::span<const std::size_t> selected, std::span<const SlotText> slotTexts, bool playing);

} // namespace guitarcomposer::plugin
