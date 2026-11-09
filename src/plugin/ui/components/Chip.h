// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>
#include <limits>
#include <vector>

namespace guitarcomposer::plugin
{

struct ChipColours
{
    juce::Colour fill;
    juce::Colour outline;
    juce::Colour text;
};

void paintChip(juce::Graphics& g, const juce::Button& chip, const ChipColours& colours);

std::int32_t chipWidth(const juce::Component& component, const juce::String& text);

std::vector<juce::Rectangle<std::int32_t>>
chipRowBounds(const std::vector<std::int32_t>& widths, std::int32_t gap,
              std::int32_t rowWidth = std::numeric_limits<std::int32_t>::max());

} // namespace guitarcomposer::plugin
