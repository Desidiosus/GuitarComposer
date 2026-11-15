// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/ErrorPopup.h"

#include "plugin/ui/Theme.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kPadding = 10;
constexpr std::int32_t kGap = 8;
constexpr float kOutlineWidth = 1.0f;
constexpr float kFillDarkening = 0.75f;

} // namespace

ErrorPopup::ErrorPopup()
{
    setInterceptsMouseClicks(false, false);
}

void ErrorPopup::show(const Component& anchor, const juce::String& message)
{
    auto& host = popupHostOf(anchor);
    message_ = message;
    if (getParentComponent() != &host)
    {
        host.addChildComponent(this);
    }

    const auto font = smallFont(anchor);
    const std::int32_t width = textWidth(font, message_) + 2 * widthForFont(anchor, kPadding);
    const std::int32_t height = juce::roundToInt(font.getHeight()) + widthForFont(anchor, kPadding);
    const auto anchorArea = host.getLocalArea(&anchor, anchor.getLocalBounds());
    const std::int32_t gap = widthForFont(anchor, kGap);
    const bool roomBelow = anchorArea.getBottom() + gap + height <= host.getHeight();
    const std::int32_t y = roomBelow ? anchorArea.getBottom() + gap : anchorArea.getY() - gap - height;
    const std::int32_t x = juce::jlimit(0, juce::jmax(0, host.getWidth() - width), anchorArea.getX());

    setBounds(x, y, width, height);
    setVisible(true);
    toFront(false);
    repaint();
}

void ErrorPopup::dismiss()
{
    setVisible(false);
}

void ErrorPopup::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    const auto area = getLocalBounds().toFloat().reduced(kOutlineWidth / 2);
    g.setColour(palette.error.interpolatedWith(palette.panel, kFillDarkening));
    g.fillRoundedRectangle(area, Metrics::kCornerRadius);
    g.setColour(palette.error);
    g.drawRoundedRectangle(area, Metrics::kCornerRadius, kOutlineWidth);
    g.setColour(palette.text);
    g.setFont(smallFont(*this));
    g.drawText(message_, getLocalBounds(), juce::Justification::centred, false);
}

} // namespace guitarcomposer::plugin
