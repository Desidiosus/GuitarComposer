// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/WordButton.h"

#include "plugin/ui/Theme.h"

#include <cmath>
#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

std::int32_t leftPaddingOf(const WordButtonStyle style, const bool hasIcon)
{
    const bool raisedWithIcon = hasIcon && style == WordButtonStyle::Raised;
    return raisedWithIcon ? Metrics::kWordButtonIconPadding : Metrics::kWordButtonPadding;
}

juce::Rectangle<float> paddedArea(const juce::Component& button, const WordButtonStyle style, const bool hasIcon,
                                  const juce::Rectangle<float> inside)
{
    return inside.withTrimmedLeft(scaledLength(button, leftPaddingOf(style, hasIcon)))
        .withTrimmedRight(scaledLength(button, Metrics::kWordButtonPadding));
}

float iconSideOf(const juce::Component& button)
{
    return iconSideFor(button, Metrics::kWordButtonIconSize);
}

float iconSpaceOf(const juce::Component& button, const bool hasIcon)
{
    return hasIcon ? iconSideOf(button) + scaledLength(button, Metrics::kWordButtonIconGap) : 0.0f;
}

float contentWidthOf(const juce::Component& button, const juce::String& text, const bool hasIcon)
{
    return iconSpaceOf(button, hasIcon) + static_cast<float>(textWidth(textFont(button), text));
}

// Text that doesn't fit between the paddings may use them.
void paintContent(juce::Graphics& g, const juce::Component& button, const WordButtonStyle style,
                  const juce::String& text, const juce::Path& icon, const juce::Rectangle<float> inside)
{
    const bool hasIcon = !icon.isEmpty();
    auto content = paddedArea(button, style, hasIcon, inside)
                       .withSizeKeepingCentre(contentWidthOf(button, text, hasIcon), inside.getHeight())
                       .getIntersection(inside);
    if (hasIcon)
    {
        const float iconSide = iconSideOf(button);
        fillIcon(g, icon, content.removeFromLeft(iconSide));
        content.removeFromLeft(scaledLength(button, Metrics::kWordButtonIconGap));
    }
    g.setFont(textFont(button));
    g.drawText(text, content, juce::Justification::centredLeft, true);
}

void paintFace(juce::Graphics& g, const juce::Component& button, const WordButtonStyle style, const juce::String& text,
               const juce::Path& icon, const ButtonState& state)
{
    const auto& palette = paletteOf(button);
    const auto pixels = pixelGridOf(g, button);
    const auto area = snappedToPixels(pixels, button.getLocalBounds().toFloat());
    const float lineWidth = pixels.size(Metrics::kOutlineWidth);
    const bool isActive = state.pressed || state.popupOpen;
    g.setColour(wordButtonFill(palette, style, isActive, state.highlighted));
    g.fillRoundedRectangle(area, Metrics::kControlRadius);

    auto inside = area;
    auto insideRadius = Metrics::kControlRadius;
    if (style == WordButtonStyle::Outlined)
    {
        g.setColour(palette.secondaryText);
        strokeInside(g, area, Metrics::kControlRadius, lineWidth);
        inside = area.reduced(lineWidth);
        insideRadius -= lineWidth;
    }
    if (state.focused)
    {
        g.setColour(palette.focus);
        strokeInside(g, inside, insideRadius, lineWidth);
    }

    g.setColour(isActive ? palette.onButtonOn : palette.text);
    paintContent(g, button, style, text, icon, inside);
}

} // namespace

juce::Colour wordButtonFill(const Palette& palette, const WordButtonStyle style, const bool isActive,
                            const bool hovered)
{
    if (isActive)
    {
        return palette.buttonOn;
    }
    if (style == WordButtonStyle::Outlined)
    {
        return hovered ? palette.controlHover : juce::Colours::transparentBlack;
    }
    return hovered ? palette.buttonHover : palette.surfaceButton;
}

std::int32_t wordButtonWidth(const juce::Component& button, const WordButtonStyle style, const juce::String& text,
                             const bool hasIcon)
{
    const auto edges = style == WordButtonStyle::Outlined ? 2 * Metrics::kOutlineWidth : 0.0f;
    const auto paddings =
        scaledToFont(button, leftPaddingOf(style, hasIcon)) + scaledToFont(button, Metrics::kWordButtonPadding);
    return static_cast<std::int32_t>(
        std::ceil(edges + static_cast<float>(paddings) + contentWidthOf(button, text, hasIcon)));
}

void paintWordButton(juce::Graphics& g, const juce::Component& button, const WordButtonStyle style,
                     const juce::String& text, const juce::Path& icon, const ButtonState& state)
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
    setMouseClickGrabsKeyboardFocus(false);
}

std::int32_t WordButton::preferredWidth() const
{
    return wordButtonWidth(*this, style_, getButtonText(), !icon_.isEmpty());
}

void WordButton::paintButton(juce::Graphics& g, const bool isMouseOver, const bool isButtonDown)
{
    paintWordButton(g, *this, style_, getButtonText(), icon_, buttonStateOf(*this, isMouseOver, isButtonDown));
}

} // namespace guitarcomposer::plugin
