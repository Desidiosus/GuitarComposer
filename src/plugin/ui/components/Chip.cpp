// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/Chip.h"

#include "plugin/ui/Theme.h"

#include <cstdint>
#include <vector>

namespace guitarcomposer::plugin
{

void paintToggleChip(juce::Graphics& g, const juce::Button& chip, const bool isMouseOver)
{
    const auto& palette = paletteOf(chip);
    const bool on = chip.getToggleState();
    paintChip(g, chip,
              {.fill = on ? palette.selection : (isMouseOver ? palette.controlHover : palette.raised),
               .outline = on ? palette.selection : palette.outline,
               .text = on ? palette.onSelection : palette.text});
}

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

std::vector<juce::Rectangle<std::int32_t>> chipRowBounds(const std::vector<std::int32_t>& widths,
                                                         const std::int32_t gap, const std::int32_t rowWidth)
{
    std::vector<juce::Rectangle<std::int32_t>> bounds;
    std::int32_t x = 0;
    std::int32_t y = 0;
    for (const auto width : widths)
    {
        if (x > 0 && x + width > rowWidth)
        {
            x = 0;
            y += Metrics::kControlHeight + gap;
        }
        bounds.emplace_back(x, y, width, Metrics::kControlHeight);
        x += width + gap;
    }
    return bounds;
}

} // namespace guitarcomposer::plugin
