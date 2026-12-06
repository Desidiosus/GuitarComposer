// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/DifficultyChecks.h"

#include "plugin/ui/Theme.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

DifficultyChecks::DifficultyChecks()
{
    for (std::size_t index = 0; index < rows_.size(); ++index)
    {
        auto& row = rows_[index];
        row.setButtonText(kDifficultyLabels[index].second);
        row.onClick = [this, level = kDifficultyLabels[index].first] { toggle(level); };
        addAndMakeVisible(row);
    }
    setValue(guitar::DifficultySet::all());
}

std::int32_t DifficultyChecks::rowHeight() const
{
    return widthForFont(*this, Metrics::kControlHeight);
}

std::int32_t DifficultyChecks::rowGap() const
{
    return widthForFont(*this, Metrics::kCheckRowGap);
}

void DifficultyChecks::resized()
{
    std::int32_t x = 0;
    for (auto& row : rows_)
    {
        row.setBounds(x, 0, row.preferredWidth(), rowHeight());
        x += row.getWidth() + rowGap();
    }
}

void DifficultyChecks::setValue(const guitar::DifficultySet chosen)
{
    chosen_ = chosen;
    for (std::size_t index = 0; index < rows_.size(); ++index)
    {
        rows_[index].setToggleState(chosen.contains(kDifficultyLabels[index].first), juce::dontSendNotification);
    }
}

juce::Point<std::int32_t> DifficultyChecks::preferredSize() const
{
    std::int32_t width = 0;
    for (const auto& row : rows_)
    {
        width += row.preferredWidth();
    }
    return {width + rowGap() * static_cast<std::int32_t>(rows_.size() - 1), rowHeight()};
}

juce::Rectangle<std::int32_t> DifficultyChecks::boundsAround(const juce::Rectangle<std::int32_t> shape) const
{
    return shape.translated(-rows_.front().boxStart(), 0);
}

void DifficultyChecks::toggle(const guitar::Difficulty level)
{
    setValue(chosen_.toggledKeepingOne(level));
    if (onChange)
    {
        onChange(chosen_);
    }
}

} // namespace guitarcomposer::plugin
