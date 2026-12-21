// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/StatusBar.h"

#include "plugin/ui/Theme.h"

#include <cstdint>
#include <optional>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kHintChecksPerSecond = 10;

} // namespace

StatusBar::StatusBar()
{
    setInterceptsMouseClicks(false, false);
}

void StatusBar::visibilityChanged()
{
    if (isVisible())
    {
        // Messages from before the bar was hidden are out of date by now.
        clearStatusMessage(*this);
        startTimerHz(kHintChecksPerSecond);
    }
    else
    {
        stopTimer();
    }
}

void StatusBar::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    g.fillAll(palette.statusBarBackground);
    g.setColour(palette.outline);
    g.fillRect(getLocalBounds().removeFromTop(1));

    const auto font = scaledFont(*this, Metrics::kStatusFontSize);
    juce::AttributedString text;
    text.setJustification(juce::Justification::centredLeft);
    text.append(displayedHint_.label, scaledFont(*this, Metrics::kStatusFontSize, FontWeight::Bold), palette.accent);
    if (displayedHint_.label.isNotEmpty())
    {
        text.append("  ", font, palette.secondaryText);
    }
    text.append(displayedHint_.text, font, palette.secondaryText);
    text.draw(g, getLocalBounds().reduced(Metrics::kStatusBarPadding, 0).toFloat());
}

void StatusBar::timerCallback()
{
    const auto hint = hintUnderMouse();
    if (hintWhenMessageDisplayed_ && hint != *hintWhenMessageDisplayed_)
    {
        clearStatusMessage(*this);
    }
    const auto message = statusMessageOf(*this);
    hintWhenMessageDisplayed_ = message ? std::optional(hint) : std::nullopt;
    if (const auto hintToDisplay = message.value_or(hint); hintToDisplay != displayedHint_)
    {
        displayedHint_ = hintToDisplay;
        repaint();
    }
}

Hint StatusBar::hintUnderMouse() const
{
    const auto* under = juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse();
    if (under != nullptr && under->isCurrentlyBlockedByAnotherModalComponent())
    {
        under = getCurrentlyModalComponent();
    }
    const bool inside = getParentComponent()->isParentOf(under);
    return inside ? hintFor(under).value_or(Hint{}) : Hint{};
}

} // namespace guitarcomposer::plugin
