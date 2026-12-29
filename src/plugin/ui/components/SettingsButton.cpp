// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/SettingsButton.h"

#include "BinaryData.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

#include <utility>

namespace guitarcomposer::plugin
{

SettingsButton::SettingsButton(const juce::String& label, const juce::String& hintText)
    : IconButton(label, iconPath(BinaryData::settings_svg, BinaryData::settings_svgSize), kIconButtonStyle)
{
    setHint(*this, {.label = label, .text = hintText});
    disableClickFocus(*this, TabStop::Keep);
}

SettingsButton::~SettingsButton()
{
    if (popup_ != nullptr)
    {
        popup_->close();
    }
}

void SettingsButton::openPopup(std::unique_ptr<Component> content, Component& anchor, const PopupEdge edge,
                               const std::int32_t gap)
{
    popup_ = &FieldPopup::open(std::move(content), anchor, edge, gap,
                               [this] { setToggleState(false, juce::dontSendNotification); });
    setToggleState(true, juce::dontSendNotification);
}

} // namespace guitarcomposer::plugin
