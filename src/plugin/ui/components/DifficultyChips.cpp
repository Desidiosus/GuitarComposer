// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/DifficultyChips.h"

#include "plugin/ui/Theme.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

DifficultyChips::DifficultyChips()
{
    for (std::size_t index = 0; index < chips_.size(); ++index)
    {
        auto& chip = chips_[index];
        chip.setButtonText(kDifficultyLabels[index].second);
        chip.onClick = [this, &chip] { toggled(chip); };
        addAndMakeVisible(chip);
    }
    setChosen(guitar::DifficultySet::all());
}

std::int32_t DifficultyChips::chipWidth(const Chip& chip) const
{
    return textWidth(textFont(*this), chip.getButtonText()) + 2 * Metrics::kChipPadding;
}

void DifficultyChips::resized()
{
    std::int32_t x = 0;
    for (auto& chip : chips_)
    {
        chip.setBounds(x, 0, chipWidth(chip), Metrics::kControlHeight);
        x += chip.getWidth() + Metrics::kChipGap;
    }
}

void DifficultyChips::setChosen(const guitar::DifficultySet chosen)
{
    for (std::size_t index = 0; index < chips_.size(); ++index)
    {
        chips_[index].setToggleState(chosen.contains(kDifficultyLabels[index].first), juce::dontSendNotification);
    }
}

juce::Point<std::int32_t> DifficultyChips::preferredSize() const
{
    std::int32_t width = -Metrics::kChipGap;
    for (const auto& chip : chips_)
    {
        width += chipWidth(chip) + Metrics::kChipGap;
    }
    return {width, Metrics::kControlHeight};
}

void DifficultyChips::toggled(Chip& chip) const
{
    guitar::DifficultySet chosen;
    for (std::size_t index = 0; index < chips_.size(); ++index)
    {
        if (chips_[index].getToggleState())
        {
            chosen = chosen.with(kDifficultyLabels[index].first);
        }
    }
    if (chosen.empty())
    {
        chip.setToggleState(true, juce::dontSendNotification);
        return;
    }
    if (onChange)
    {
        onChange(chosen);
    }
}

void DifficultyChips::Chip::paintButton(juce::Graphics& g, bool, bool)
{
    const auto& palette = paletteOf(*this);
    const auto chip = getLocalBounds().toFloat().reduced(0.5f);
    const bool on = getToggleState();
    g.setColour(on ? palette.scaleNote : palette.raised);
    g.fillRoundedRectangle(chip, Metrics::kCornerRadius - 2);
    g.setColour(hasKeyboardFocus(false) ? palette.focus : on ? palette.scaleRoot : palette.outline);
    g.drawRoundedRectangle(chip, Metrics::kCornerRadius - 2, 1.0f);
    g.setColour(on ? palette.text : palette.dimText);
    g.setFont(textFont(*this));
    g.drawText(getButtonText(), chip, juce::Justification::centred);
}

} // namespace guitarcomposer::plugin
