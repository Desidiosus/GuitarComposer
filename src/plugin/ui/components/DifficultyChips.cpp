// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/DifficultyChips.h"

#include "plugin/ui/Theme.h"
#include "plugin/ui/components/Chip.h"

#include <cstdint>
#include <ranges>
#include <vector>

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

std::vector<juce::Rectangle<std::int32_t>> DifficultyChips::chipBounds() const
{
    return chipRowBounds(
        chips_ | std::views::transform([this](const Chip& chip) { return chipWidth(*this, chip.getButtonText()); }) |
            std::ranges::to<std::vector>(),
        Metrics::kChipGap);
}

void DifficultyChips::resized()
{
    const auto bounds = chipBounds();
    for (std::size_t index = 0; index < chips_.size(); ++index)
    {
        chips_[index].setBounds(bounds[index]);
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
    return chipBounds().back().getBottomRight();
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
