// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/settings/SettingsPage.h"

#include "plugin/ui/Theme.h"

#include <cstdint>
#include <memory>
#include <utility>

namespace guitarcomposer::plugin
{

void SettingsPage::addGroup(const juce::String& heading)
{
    auto& label = *headings_.emplace_back(std::make_unique<juce::Label>(heading, heading.toUpperCase()));
    label.setBorderSize({});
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

std::int32_t SettingsPage::heightOf(const Entry& entry)
{
    if (entry.row == nullptr)
    {
        return Metrics::kHeadingHeight;
    }
    return entry.row->isVisible() ? entry.row->preferredHeight() : 0;
}

juce::BorderSize<std::int32_t> SettingsPage::padding() const
{
    const std::int32_t side = widthForFont(*this, Metrics::kDialogPadding);
    return {widthForFont(*this, Metrics::kDialogPageTopPadding), side, side, side};
}

std::int32_t SettingsPage::preferredHeight() const
{
    std::int32_t height = padding().getTopAndBottom();
    for (const auto& entry : entries_)
    {
        height += heightOf(entry);
    }
    return height;
}

void SettingsPage::lookAndFeelChanged()
{
    for (const auto& heading : headings_)
    {
        heading->setFont(smallBoldFont(*this));
        heading->setColour(juce::Label::textColourId, paletteOf(*this).parchment);
    }
    resized();
}

void SettingsPage::resized()
{
    juce::FlexBox column;
    column.flexDirection = juce::FlexBox::Direction::column;
    for (const auto& entry : entries_)
    {
        auto item = juce::FlexItem().withHeight(static_cast<float>(heightOf(entry))).withFlex(0.0f, 0.0f);
        item.associatedComponent = entry.component;
        column.items.add(item);
    }
    column.performLayout(padding().subtractedFrom(getLocalBounds()));
}

} // namespace guitarcomposer::plugin
