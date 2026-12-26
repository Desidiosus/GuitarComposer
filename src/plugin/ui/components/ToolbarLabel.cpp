// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/ToolbarLabel.h"

#include "plugin/ui/Theme.h"

namespace guitarcomposer::plugin
{

void setUpToolbarLabel(juce::Label& label)
{
    label.setBorderSize({});
    label.setJustificationType(juce::Justification::centredRight);
}

void updateToolbarLabelLook(juce::Label& label)
{
    label.setFont(textFont(label));
    label.setColour(juce::Label::textColourId, paletteOf(label).secondaryText);
}

} // namespace guitarcomposer::plugin
