// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/settings/SettingRow.h"

#include "plugin/ui/Theme.h"

#include <algorithm>
#include <cstdint>

namespace guitarcomposer::plugin
{

SettingRow::SettingRow(const juce::String& label, SettingControl& control, const Hint& hint,
                       const std::int32_t labelColumnWidth)
    : label_(label, label), control_(control), labelColumnWidth_(labelColumnWidth)
{
    setHint(*this, hint);
    label_.setBorderSize({});
    label_.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(label_);
    addAndMakeVisible(control_);
}

SettingRow::SettingRow(const juce::String& label, SettingControl& control, const juce::String& hintText,
                       const std::int32_t labelColumnWidth)
    : SettingRow(label, control, Hint{.label = label, .text = hintText}, labelColumnWidth)
{
}

std::int32_t SettingRow::preferredWidth() const
{
    return scaledToFont(*this, labelColumnWidth_) + control_.preferredSize().x;
}

std::int32_t SettingRow::preferredHeight() const
{
    return std::max(control_.preferredSize().y, scaledToFont(*this, Metrics::kControlHeight)) +
           2 * scaledToFont(*this, Metrics::kRowPadding);
}

void SettingRow::resized()
{
    const std::int32_t labelWidth = scaledToFont(*this, labelColumnWidth_);
    label_.setBounds(getLocalBounds().withWidth(labelWidth));
    const auto [width, height] = control_.preferredSize();
    control_.setBounds(control_.boundsAround({labelWidth, (getHeight() - height) / 2, width, height}));
}

void SettingRow::lookAndFeelChanged()
{
    label_.setFont(textFont(*this));
    label_.setColour(juce::Label::textColourId, paletteOf(*this).secondaryText);
    resized();
}

void SettingRow::parentHierarchyChanged()
{
    lookAndFeelChanged();
}

} // namespace guitarcomposer::plugin
