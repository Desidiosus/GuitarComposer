// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/Chip.h"

#include "plugin/ui/Theme.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

void paintChip(juce::Graphics& g, const juce::Button& chip, const ChipColours& colours)
{
    const auto area = chip.getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(colours.fill);
    g.fillRoundedRectangle(area, Metrics::kCornerRadius - 2);
    g.setColour(chip.hasKeyboardFocus(false) ? paletteOf(chip).focus : colours.outline);
    g.drawRoundedRectangle(area, Metrics::kCornerRadius - 2, 1.0f);
    g.setColour(colours.text);
    g.setFont(textFont(chip));
    g.drawText(chip.getButtonText(), area, juce::Justification::centred);
}

std::int32_t chipWidth(const juce::Component& component, const juce::String& text)
{
    return textWidth(textFont(component), text) + 2 * Metrics::kChipPadding;
}

} // namespace guitarcomposer::plugin
