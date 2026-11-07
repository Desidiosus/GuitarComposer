// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/DifficultyChips.h"

#include "plugin/ui/Theme.h"
#include "plugin/ui/components/Chip.h"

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

void DifficultyChips::resized()
{
    std::int32_t x = 0;
    for (auto& chip : chips_)
    {
        chip.setBounds(x, 0, chipWidth(*this, chip.getButtonText()), Metrics::kControlHeight);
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
        width += chipWidth(*this, chip.getButtonText()) + Metrics::kChipGap;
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
    const bool on = getToggleState();
    paintChip(g, *this,
              {.fill = on ? palette.scaleNote : palette.raised,
               .outline = on ? palette.scaleRoot : palette.outline,
               .text = on ? palette.text : palette.dimText});
}

} // namespace guitarcomposer::plugin
