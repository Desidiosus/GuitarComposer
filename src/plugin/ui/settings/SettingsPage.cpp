// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/settings/SettingsPage.h"

#include "plugin/ui/Theme.h"

#include <cstdint>
#include <memory>
#include <numeric>
#include <ranges>
#include <utility>

namespace guitarcomposer::plugin
{

void SettingsPage::addGroup(const juce::String& heading)
{
    auto& label = *headings_.emplace_back(std::make_unique<juce::Label>(heading, heading));
    label.setJustificationType(juce::Justification::bottomLeft);
    addAndMakeVisible(label);
    entries_.push_back({.component = &label});
}

SettingRow& SettingsPage::addRow(const juce::String& label, SettingControl& control, const juce::String& hintText)
{
    return addOwnedRow(std::make_unique<SettingRow>(label, control, hintText));
}

SettingRow& SettingsPage::addOwnedRow(std::unique_ptr<SettingRow> row)
{
    auto& added = *rows_.emplace_back(std::move(row));
    entries_.push_back({.component = &added, .row = &added});
    addAndMakeVisible(added);
    return added;
}

void SettingsPage::refresh()
{
    for (const auto& refreshRow : refreshers_)
    {
        refreshRow();
    }
}

std::vector<std::int32_t> SettingsPage::entryHeights() const
{
    const std::int32_t headingHeight = widthForFont(*this, Metrics::kHeadingHeight);
    const std::int32_t groupGap = widthForFont(*this, Metrics::kSettingsGroupGap);
    std::vector<std::int32_t> heights;
    for (const auto& entry : entries_)
    {
        if (entry.row == nullptr)
        {
            heights.push_back(heights.empty() ? headingHeight : headingHeight + groupGap);
            continue;
        }
        heights.push_back(entry.row->isVisible() ? entry.row->preferredHeight() : 0);
    }
    return heights;
}

juce::BorderSize<std::int32_t> SettingsPage::padding() const
{
    const std::int32_t side = widthForFont(*this, Metrics::kDialogPadding);
    return {widthForFont(*this, Metrics::kDialogPageTopPadding), side, side, side};
}

std::int32_t SettingsPage::preferredHeight() const
{
    const auto heights = entryHeights();
    return padding().getTopAndBottom() + std::accumulate(heights.begin(), heights.end(), 0);
}

void SettingsPage::lookAndFeelChanged()
{
    const auto& palette = paletteOf(*this);
    const juce::BorderSize<std::int32_t> textInset{0, 0, widthForFont(*this, Metrics::kSettingsHeadingBottomInset), 0};
    for (const auto& heading : headings_)
    {
        heading->setFont(boldFont(*this));
        heading->setColour(juce::Label::textColourId, palette.bone);
        heading->setBorderSize(textInset);
    }
    resized();
}

void SettingsPage::resized()
{
    const auto heights = entryHeights();
    juce::FlexBox column;
    column.flexDirection = juce::FlexBox::Direction::column;
    for (const auto& [entry, height] : std::views::zip(entries_, heights))
    {
        auto item = juce::FlexItem().withHeight(static_cast<float>(height)).withFlex(0.0f, 0.0f);
        item.associatedComponent = entry.component;
        column.items.add(item);
    }
    column.performLayout(padding().subtractedFrom(getLocalBounds()));
}

} // namespace guitarcomposer::plugin
