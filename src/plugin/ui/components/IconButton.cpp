// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/IconButton.h"

#include "plugin/ui/Theme.h"

#include <algorithm>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

juce::Colour iconColour(const Palette& palette, const ButtonState& state, const bool looksOpen)
{
    if (!state.enabled)
    {
        return palette.parchment.withMultipliedAlpha(Metrics::kDisabledAlpha);
    }
    if (looksOpen)
    {
        return palette.onToggleOn;
    }
    return state.highlighted ? palette.bone : palette.parchment;
}

} // namespace

void paintIconButton(juce::Graphics& g, const juce::Component& component, const juce::Rectangle<float> area,
                     const juce::Path& icon, const IconButtonStyle& style, const ButtonState& state)
{
    const auto& palette = paletteOf(component);
    const bool looksOpen = state.enabled && (state.popupOpen || state.pressed);
    if (const bool hovered = state.enabled && state.highlighted; looksOpen || hovered)
    {
        g.setColour(looksOpen ? palette.toggleOn : palette.controlHover);
        g.fillRoundedRectangle(area, Metrics::kControlRadius);
    }

    const float iconSize =
        std::min(area.getWidth(), area.getHeight()) * style.iconSize * Metrics::kIconCanvasScale / style.buttonSize;
    g.setColour(iconColour(palette, state, looksOpen));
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
