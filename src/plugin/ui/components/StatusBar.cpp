// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/StatusBar.h"

#include "plugin/ui/Theme.h"

#include <cstdint>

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
    g.fillAll(palette.ebony);
    g.setColour(palette.outline);
    g.fillRect(getLocalBounds().removeFromTop(1));

    const auto font = scaledFont(*this, Metrics::kStatusFontSize);
    juce::AttributedString text;
    text.setJustification(juce::Justification::centredLeft);
    text.append(shown_.label, scaledFont(*this, Metrics::kStatusFontSize, FontWeight::Bold), palette.amber);
    if (shown_.label.isNotEmpty())
    {
        text.append("  ", font, palette.parchment);
    }
    text.append(shown_.text, font, palette.parchment);
    text.draw(g, getLocalBounds().reduced(Metrics::kStatusBarPadding, 0).toFloat());
}

void StatusBar::timerCallback()
{
    const auto* under = juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse();
    if (under != nullptr && under->isCurrentlyBlockedByAnotherModalComponent())
    {
        under = juce::Component::getCurrentlyModalComponent();
    }
    const bool inside = getParentComponent()->isParentOf(under);
    if (const auto hint = inside ? hintFor(under).value_or(Hint{}) : Hint{}; hint != shown_)
    {
        shown_ = hint;
        repaint();
    }
}

} // namespace guitarcomposer::plugin
