// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/IconButton.h"

#include "plugin/ui/Theme.h"

#include <algorithm>
#include <utility>

namespace guitarcomposer::plugin
{

IconButton::IconButton(const juce::String& name, juce::Path icon, const IconButtonStyle& style)
    : Button(name), icon_(std::move(icon)), style_(style)
{
}

juce::Rectangle<float> IconButton::iconArea(const juce::Rectangle<float> area) const
{
    const float iconSize = std::min(area.getWidth(), area.getHeight()) * style_.iconScale;
    return area.withSizeKeepingCentre(iconSize, iconSize);
}

void IconButton::paintButton(juce::Graphics& g, const bool isMouseOver, const bool isButtonDown)
{
    const auto& palette = paletteOf(*this);
    const auto area = getLocalBounds().toFloat();
    const bool enabled = isEnabled();
    const auto face = enabled && style_.showsPressed && isButtonDown ? palette.selection
                      : enabled && isMouseOver                       ? palette.controlHover
                                                                     : palette.control;
    g.setColour(face);
    g.fillRoundedRectangle(area, style_.cornerRadius);

    g.setColour(enabled ? palette.text : palette.dimText);
    g.fillPath(icon_, icon_.getTransformToScaleToFit(iconArea(area), true));
}

} // namespace guitarcomposer::plugin
