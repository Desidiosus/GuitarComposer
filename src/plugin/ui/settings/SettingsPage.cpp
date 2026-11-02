// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/settings/SettingsPage.h"

#include "plugin/ui/Theme.h"

#include <memory>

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

void SettingsPage::addRow(SettingRow& row)
{
    entries_.push_back({.component = &row, .row = &row});
    addAndMakeVisible(row);
}

int SettingsPage::heightOf(const Entry& entry)
{
    if (entry.row == nullptr)
    {
        return Metrics::kHeadingHeight;
    }
    return entry.row->isVisible() ? entry.row->preferredHeight() : 0;
}

int SettingsPage::preferredHeight() const
{
    int height = 0;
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
        heading->setFont(smallFont(*this).boldened());
        heading->setColour(juce::Label::textColourId, paletteOf(*this).dimText);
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
    column.performLayout(getLocalBounds());
}

} // namespace guitarcomposer::plugin
