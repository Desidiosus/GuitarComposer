// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/IconButton.h"

#include "plugin/ui/Theme.h"

#include <algorithm>
#include <utility>

namespace guitarcomposer::plugin
{

void paintIconButton(juce::Graphics& g, const juce::Component& button, const juce::Path& icon,
                     const IconButtonStyle& style, const IconButtonState& state)
{
    const auto& palette = paletteOf(button);
    const auto area = button.getLocalBounds().toFloat();
    const bool on = state.enabled && state.on;
    const auto face = on || (state.enabled && style.showsPressed && state.pressed) ? palette.selection
                      : state.enabled && state.highlighted                         ? palette.controlHover
                                                                                   : palette.control;
    g.setColour(face);
    g.fillRoundedRectangle(area, style.cornerRadius);

    const float iconSize = std::min(area.getWidth(), area.getHeight()) * style.iconScale;
    g.setColour(on ? palette.onSelection : state.enabled ? palette.bone : palette.parchment);
    fillIcon(g, icon, area.withSizeKeepingCentre(iconSize, iconSize));
}

IconButton::IconButton(const juce::String& name, juce::Path icon, const IconButtonStyle& style)
    : Button(name), icon_(std::move(icon)), style_(style)
{
}

void IconButton::setIcon(juce::Path icon)
{
    icon_ = std::move(icon);
    repaint();
}

void IconButton::paintButton(juce::Graphics& g, const bool isMouseOver, const bool isButtonDown)
{
    paintIconButton(
        g, *this, icon_, style_,
        {.enabled = isEnabled(), .highlighted = isMouseOver, .pressed = isButtonDown, .on = getToggleState()});
}

} // namespace guitarcomposer::plugin
