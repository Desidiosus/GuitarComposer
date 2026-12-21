// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/HeaderMenuButton.h"

#include "plugin/ui/Depth.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/ButtonState.h"
#include "plugin/ui/components/WordButton.h"

#include <cmath>

namespace guitarcomposer::plugin
{

HeaderMenuButton::HeaderMenuButton() : Button({})
{
    setMouseClickGrabsKeyboardFocus(false);
}

std::int32_t HeaderMenuButton::preferredWidth() const
{
    const auto width = scaledLength(*this, Metrics::kHeaderMenuButtonLeftPadding) +
                       juce::GlyphArrangement::getStringWidth(titleFont(*this), getButtonText()) +
                       scaledLength(*this, Metrics::kHeaderMenuButtonIconGap) +
                       iconSideFor(*this, Metrics::kHeaderIconSize) +
                       scaledLength(*this, Metrics::kHeaderMenuButtonRightPadding);
    return static_cast<std::int32_t>(std::ceil(width));
}

void HeaderMenuButton::paintButton(juce::Graphics& g, const bool isMouseOver, const bool isButtonDown)
{
    const auto& palette = paletteOf(*this);
    const auto state = buttonStateOf(*this, isMouseOver, isButtonDown);
    const bool isActive = state.pressed || state.popupOpen;
    const auto area = snappedToPixels(pixelGridOf(g, *this), getLocalBounds().toFloat());
    paintHeaderButtonFill(g, palette, area,
                          wordButtonFill(palette, WordButtonStyle::Raised, isActive, state.highlighted));

    auto content = area.withTrimmedLeft(scaledLength(*this, Metrics::kHeaderMenuButtonLeftPadding))
                       .withTrimmedRight(scaledLength(*this, Metrics::kHeaderMenuButtonRightPadding));
    const auto iconArea = content.removeFromRight(iconSideFor(*this, Metrics::kHeaderIconSize));
    content.removeFromRight(scaledLength(*this, Metrics::kHeaderMenuButtonIconGap));
    g.setColour(isActive ? palette.onButtonOn : palette.text);
    g.setFont(titleFont(*this));
    g.drawText(getButtonText(), content, juce::Justification::centredLeft, false);
    if (!isActive && !state.highlighted)
    {
        g.setColour(palette.secondaryText);
    }
    fillIcon(g, unfoldMoreIcon(), iconArea);
}

} // namespace guitarcomposer::plugin
