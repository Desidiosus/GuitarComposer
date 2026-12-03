// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/BottomPanel.h"

#include "plugin/ui/Theme.h"

namespace guitarcomposer::plugin
{

BottomPanel::BottomPanel(juce::Component& scales) : scales_(scales)
{
    addAndMakeVisible(scales_);
}

void BottomPanel::paint(juce::Graphics& g)
{
    fillPanel(g, *this, getLocalBounds().toFloat());
    drawTitle(g, *this, "Scales", titleArea());
}

void BottomPanel::resized()
{
    scales_.setBounds(getLocalBounds().withTop(titleArea().getBottom()));
}

juce::Rectangle<std::int32_t> BottomPanel::titleArea() const
{
    return getLocalBounds()
        .reduced(Metrics::kGutter, widthForFont(*this, Metrics::kGap))
        .removeFromTop(widthForFont(*this, Metrics::kControlHeight));
}

} // namespace guitarcomposer::plugin
