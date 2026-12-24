// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/chords/ChordBlockFit.h"
#include "plugin/ui/Theme.h"

#include <array>
#include <juce_gui_basics/juce_gui_basics.h>
#include <utility>

namespace guitarcomposer::plugin
{

inline constexpr float kBlockInset = 2.0f;
inline constexpr float kPlayheadWidth = 2.0f;
inline constexpr float kBarLineWidth = 2.0f;
inline constexpr float kRulerTextInset = 5.0f;
inline constexpr float kRepeatCountBarNumberGap = 1.0f;
inline constexpr float kRepeatCountBracketGap = 1.0f;
inline constexpr std::array kChordNameFontSizes{Metrics::kChordNameFontSize, Metrics::kFontSize,
                                                Metrics::kSmallFontSize};

inline juce::Font blockNameFont(const juce::Component& component, const NameSize size, const bool rest)
{
    return scaledFont(component, kChordNameFontSizes[std::to_underlying(size)],
                      rest ? FontWeight::Regular : FontWeight::Bold);
}

} // namespace guitarcomposer::plugin
