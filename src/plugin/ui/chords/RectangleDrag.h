// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/chords/ChordSelection.h"
#include "plugin/ui/Hint.h"

#include <cstddef>
#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <span>

namespace guitarcomposer::plugin
{

struct RectangleDrag
{
    juce::Point<std::int32_t> start;
    ChordSelection selectionBefore;
    bool addsToSelection = false;
    std::optional<juce::Rectangle<std::int32_t>> rectangle{};

    void resizeWithAutoScroll(const juce::Component& content, const juce::MouseEvent& event, std::int32_t edgeSize);
    [[nodiscard]] ChordSelection selectionWithTouched(std::span<const juce::Rectangle<std::int32_t>> areas) const;
};

RectangleDrag startRectangleDrag(const juce::MouseEvent& event, const ChordSelection& selection);
Hint rectangleDragHint(std::size_t selectedCount);

} // namespace guitarcomposer::plugin
