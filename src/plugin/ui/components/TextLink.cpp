// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/TextLink.h"

#include "plugin/ui/Theme.h"

#include <algorithm>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr float kUnderlineThickness = 1.0f;

// The font's descent ends a little below its lowest letters, so an underline there doesn't touch them.
void drawUnderline(const juce::Graphics& g, const juce::Font& font, const juce::Rectangle<float> textArea,
                   const PixelGrid& pixels)
{
    const float baseline = textArea.getCentreY() + (font.getAscent() - font.getDescent()) / 2.0f;
    g.fillRect(textArea.getX(), pixels.y(baseline) + pixels.size(font.getDescent()), textArea.getWidth(),
               pixels.size(kUnderlineThickness));
}

} // namespace

float fittedTextWidth(const juce::Font& font, const juce::String& text, const juce::Rectangle<float> area)
{
    return std::min(static_cast<float>(textWidth(font, text)), area.getWidth());
}

TextLink::TextLink(std::function<LinkLook()> look, std::function<void()> onClick)
    : look_(std::move(look)), onClick_(std::move(onClick))
{
    if (onClick_)
    {
        setRepaintsOnMouseActivity(true);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }
}

void TextLink::paint(juce::Graphics& g)
{
    const auto [font, text, colour, justification] = look_();
    const auto area = getLocalBounds().toFloat();
    g.setFont(font);
    g.setColour(colour);
    g.drawText(text, area, justification, true);
    if (onClick_ && isMouseOver())
    {
        const juce::Rectangle textArea{fittedTextWidth(font, text, area), area.getHeight()};
        drawUnderline(g, font, justification.appliedToRectangle(textArea, area), pixelGridOf(g, *this));
    }
}

void TextLink::mouseUp(const juce::MouseEvent& event)
{
    if (onClick_ && !event.source.hasMovedSignificantlySincePressed())
    {
        onClick_();
    }
}

} // namespace guitarcomposer::plugin
