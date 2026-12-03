// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/WordButton.h"

#include "plugin/ui/Theme.h"

#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

juce::Colour fillOf(const Palette& palette, const WordButtonStyle style, const bool looksHeld, const bool hovered)
{
    if (looksHeld)
    {
        return palette.buttonOn;
    }
    if (style == WordButtonStyle::Outlined)
    {
        return hovered ? palette.controlHover : juce::Colours::transparentBlack;
    }
    return hovered ? palette.buttonHover : palette.barButton;
}

std::int32_t leftPaddingOf(const WordButtonStyle style, const bool hasIcon)
{
    const bool raisedWithIcon = hasIcon && style == WordButtonStyle::Raised;
    return raisedWithIcon ? Metrics::kWordButtonIconPadding : Metrics::kWordButtonPadding;
}

juce::Rectangle<float> paddedArea(const juce::Component& button, const WordButtonStyle style, const bool hasIcon,
                                  const juce::Rectangle<float> inside)
{
    return inside.withTrimmedLeft(static_cast<float>(widthForFont(button, leftPaddingOf(style, hasIcon))))
        .withTrimmedRight(static_cast<float>(widthForFont(button, Metrics::kWordButtonPadding)));
}

// Text that doesn't fit between the paddings may use them.
void paintContent(juce::Graphics& g, const juce::Component& button, const WordButtonStyle style,
                  const juce::String& text, const juce::Path& icon, const juce::Rectangle<float> inside)
{
    const auto font = textFont(button);
    const float iconSide = Metrics::kWordButtonIconSize * Metrics::kIconCanvasScale * fontScaleOf(button);
    const float iconSpace =
        icon.isEmpty() ? 0.0f : iconSide + static_cast<float>(widthForFont(button, Metrics::kWordButtonIconGap));
    const float contentWidth = iconSpace + static_cast<float>(textWidth(font, text));
    auto content = paddedArea(button, style, !icon.isEmpty(), inside)
                       .withSizeKeepingCentre(contentWidth, inside.getHeight())
                       .getIntersection(inside);
    if (!icon.isEmpty())
    {
        fillIcon(g, icon, content.removeFromLeft(iconSide));
        content.removeFromLeft(static_cast<float>(widthForFont(button, Metrics::kWordButtonIconGap)));
    }
    g.setFont(font);
    g.drawText(text, content, juce::Justification::centredLeft, true);
}

void paintFace(juce::Graphics& g, const juce::Component& button, const WordButtonStyle style, const juce::String& text,
               const juce::Path& icon, const WordButtonState& state)
{
    const auto& palette = paletteOf(button);
    const auto pixels = pixelGridOf(g, button);
    const auto area = onPixels(pixels, button.getLocalBounds().toFloat());
    const float lineWidth = pixels.size(Metrics::kOutlineWidth);
    const bool looksHeld = state.pressed || state.popupOpen;
    g.setColour(fillOf(palette, style, looksHeld, state.highlighted));
    g.fillRoundedRectangle(area, Metrics::kControlRadius);

    auto inside = area;
    auto insideRadius = Metrics::kControlRadius;
    if (style == WordButtonStyle::Outlined)
    {
        g.setColour(palette.parchment);
        strokeInside(g, area, Metrics::kControlRadius, lineWidth);
        inside = area.reduced(lineWidth);
        insideRadius -= lineWidth;
    }
    if (state.focused)
    {
        g.setColour(palette.focus);
        strokeInside(g, inside, insideRadius, lineWidth);
    }

    g.setColour(looksHeld ? palette.onButtonOn : palette.bone);
    paintContent(g, button, style, text, icon, inside);
}

} // namespace

WordButtonState wordButtonStateOf(const juce::Button& button, const bool isMouseOver, const bool isButtonDown)
{
    return {.enabled = button.isEnabled(),
            .highlighted = isMouseOver,
            .pressed = isButtonDown,
            .popupOpen = button.getToggleState(),
            .focused = button.hasKeyboardFocus(false)};
}

void paintWordButton(juce::Graphics& g, const juce::Component& button, const WordButtonStyle style,
                     const juce::String& text, const juce::Path& icon, const WordButtonState& state)
{
    if (state.enabled)
    {
        paintFace(g, button, style, text, icon, state);
        return;
    }
    g.beginTransparencyLayer(Metrics::kDisabledAlpha);
    paintFace(g, button, style, text, icon, {.enabled = false});
    g.endTransparencyLayer();
}

WordButton::WordButton(const juce::String& label, const WordButtonStyle style, juce::Path icon)
    : Button(label), style_(style), icon_(std::move(icon))
{
}

void WordButton::paintButton(juce::Graphics& g, const bool isMouseOver, const bool isButtonDown)
{
    paintWordButton(g, *this, style_, getButtonText(), icon_, wordButtonStateOf(*this, isMouseOver, isButtonDown));
}

} // namespace guitarcomposer::plugin
