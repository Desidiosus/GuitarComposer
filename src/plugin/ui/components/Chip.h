// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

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

} // namespace guitarcomposer::plugin
