// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/DifficultyChips.h"

#include "plugin/ui/Theme.h"

#include <cstdint>
#include <vector>

namespace guitarcomposer::plugin
{

DifficultyChips::DifficultyChips()
{
    for (std::size_t index = 0; index < chips_.size(); ++index)
    {
        auto& chip = chips_[index];
        chip.setButtonText(kDifficultyLabels[index].second);
        chip.onClick = [this, level = kDifficultyLabels[index].first] { toggle(level); };
        addAndMakeVisible(chip);
    }
    setValue(guitar::DifficultySet::all());
}

std::vector<juce::Rectangle<std::int32_t>> DifficultyChips::chipBounds() const
{
    return chipRowBounds(*this, chips_, Metrics::kChipGap);
}

void DifficultyChips::resized()
{
    placeChips(chips_, chipBounds());
}

void DifficultyChips::setValue(const guitar::DifficultySet chosen)
{
    chosen_ = chosen;
    for (std::size_t index = 0; index < chips_.size(); ++index)
    {
        chips_[index].setToggleState(chosen.contains(kDifficultyLabels[index].first), juce::dontSendNotification);
    }
}

juce::Point<std::int32_t> DifficultyChips::preferredSize() const
{
    return chipBounds().back().getBottomRight();
}

void DifficultyChips::toggle(const guitar::Difficulty level)
{
    const auto toggled = chosen_.toggled(level);
    setValue(toggled);
    if (onChange)
    {
        onChange(toggled);
    }
}

} // namespace guitarcomposer::plugin
