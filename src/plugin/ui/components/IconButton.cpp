// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/IconButton.h"

#include "plugin/ui/Theme.h"

#include <algorithm>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

juce::Colour iconColour(const Palette& palette, const ButtonState& state, const bool isActive)
{
    if (!state.enabled)
    {
        return palette.secondaryText.withMultipliedAlpha(Metrics::kDisabledAlpha);
    }
    if (isActive)
    {
        return palette.onToggleOn;
    }
    return state.highlighted ? palette.text : palette.secondaryText;
}

} // namespace

void paintIconButton(juce::Graphics& g, const juce::Component& component, const juce::Rectangle<float> area,
                     const juce::Path& icon, const IconButtonStyle& style, const ButtonState& state)
{
    const auto& palette = paletteOf(component);
    const bool isActive = state.enabled && (state.popupOpen || state.pressed);
    if (const bool hovered = state.enabled && state.highlighted; isActive || hovered)
    {
        g.setColour(isActive ? palette.toggleOn : palette.controlHover);
        g.fillRoundedRectangle(area, Metrics::kControlRadius);
    }

    const float iconSize =
        std::min(area.getWidth(), area.getHeight()) * style.iconSize * Metrics::kIconCanvasScale / style.buttonSize;
    g.setColour(iconColour(palette, state, isActive));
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
    paintIconButton(g, *this, getLocalBounds().toFloat(), icon_, style_,
                    buttonStateOf(*this, isMouseOver, isButtonDown));
}

void showPlayOrStop(IconButton& button, const bool playing)
{
    button.setIcon(playOrStopIcon(playing));
    button.setButtonText(playing ? "Stop" : "Play");
}

} // namespace guitarcomposer::plugin
