// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/Chip.h"

#include "plugin/ui/Theme.h"

#include <cstdint>
#include <vector>

namespace guitarcomposer::plugin
{

ToggleChip::ToggleChip(const juce::String& label) : Button(label)
{
    setClickingTogglesState(true);
}

void ToggleChip::paintButton(juce::Graphics& g, const bool isMouseOver, bool)
{
    if (isEnabled())
    {
        paintChip(g, isMouseOver);
        return;
    }
    g.beginTransparencyLayer(Metrics::kDisabledAlpha);
    paintChip(g, isMouseOver);
    g.endTransparencyLayer();
}

void ToggleChip::paintChip(juce::Graphics& g, const bool isMouseOver) const
{
    const auto& palette = paletteOf(*this);
    const bool on = getToggleState();
    const auto offFill = isMouseOver ? palette.controlHover : palette.raised;
    const auto outline = on ? palette.selection : palette.outline;
    const auto area = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(on ? palette.selection : offFill);
    g.fillRoundedRectangle(area, Metrics::kCornerRadius - 2);
    g.setColour(hasKeyboardFocus(false) ? palette.focus : outline);
    g.drawRoundedRectangle(area, Metrics::kCornerRadius - 2, 1.0f);
    g.setColour(on ? palette.onSelection : palette.text);
    g.setFont(textFont(*this));
    g.drawText(getButtonText(), area, juce::Justification::centred);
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
