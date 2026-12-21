// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/IconButton.h"

#include "plugin/ui/Theme.h"

#include <algorithm>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

bool isActive(const ButtonState& state)
{
    return state.enabled && (state.popupOpen || state.pressed);
}

juce::Colour iconColour(const Palette& palette, const ButtonState& state)
{
    if (!state.enabled)
    {
        return palette.secondaryText.withMultipliedAlpha(Metrics::kDisabledAlpha);
    }
    if (isActive(state))
    {
        return palette.onToggleOn;
    }
    return state.highlighted ? palette.text : palette.secondaryText;
}

} // namespace

void drawButtonTile(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> area,
                    const ButtonState& state)
{
    const bool active = isActive(state);
    if (const bool hovered = state.enabled && state.highlighted; active || hovered)
    {
        g.setColour(active ? palette.toggleOn : palette.controlHover);
        g.fillRoundedRectangle(area, Metrics::kControlRadius);
    }
}

void paintIconButton(juce::Graphics& g, const juce::Component& component, const juce::Rectangle<float> area,
                     const juce::Path& icon, const IconButtonStyle& style, const ButtonState& state)
{
    const auto& palette = paletteOf(component);
    drawButtonTile(g, palette, area, state);

    const float iconSize =
        std::min(area.getWidth(), area.getHeight()) * style.iconSize * Metrics::kIconCanvasScale / style.buttonSize;
    g.setColour(iconColour(palette, state));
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

void setPlayOrStop(IconButton& button, const bool playing)
{
    button.setIcon(playOrStopIcon(playing));
    button.setButtonText(playing ? "Stop" : "Play");
}

} // namespace guitarcomposer::plugin
