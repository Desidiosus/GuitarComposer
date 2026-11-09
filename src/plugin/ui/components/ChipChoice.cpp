// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/ChipChoice.h"

#include "plugin/ui/Theme.h"
#include "plugin/ui/components/Chip.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <ranges>
#include <vector>

namespace guitarcomposer::plugin
{

ChipChoice::Chip::Chip(const juce::String& name) : Button(name) {}

void ChipChoice::Chip::paintButton(juce::Graphics& g, const bool isMouseOver, bool)
{
    const auto& palette = paletteOf(*this);
    const bool on = getToggleState();
    paintChip(g, *this,
              {.fill = on ? palette.selection : (isMouseOver ? palette.controlHover : palette.raised),
               .outline = on ? palette.selection : palette.outline,
               .text = on ? palette.onSelection : palette.text});
}

ChipChoice::ChipChoice(const std::vector<Option>& options)
{
    for (const auto& option : options)
    {
        addOption(*chips_.emplace_back(std::make_unique<Chip>(option)));
    }
    setSelectedIndex(0);
}

std::vector<juce::Rectangle<std::int32_t>> ChipChoice::chipBounds(const std::int32_t rowWidth) const
{
    return chipRowBounds(chips_ |
                             std::views::transform([this](const std::unique_ptr<Chip>& chip)
                                                   { return chipWidth(*this, chip->getButtonText()); }) |
                             std::ranges::to<std::vector>(),
                         Metrics::kGap, rowWidth);
}

std::int32_t ChipChoice::heightFor(const std::int32_t width) const
{
    return chipBounds(width).back().getBottom();
}

void ChipChoice::resized()
{
    const auto bounds = chipBounds(getWidth());
    for (std::size_t index = 0; index < chips_.size(); ++index)
    {
        chips_[index]->setBounds(bounds[index]);
    }
}

} // namespace guitarcomposer::plugin
