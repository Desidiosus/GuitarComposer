// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/BottomPanel.h"

#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

namespace guitarcomposer::plugin
{

BottomPanel::BottomPanel(juce::Component& scales) : scales_(scales)
{
    switch_.onChange = [this](const BottomTab tab) { show(tab); };
    setHint(switch_, {.label = "Panel", .text = "Show the scales or the voicings."});
    addAndMakeVisible(switch_);
    addAndMakeVisible(scales_);
    show(BottomTab::Scales);
}

void BottomPanel::show(const BottomTab tab)
{
    switch_.setValue(tab);
    scales_.setVisible(tab == BottomTab::Scales);
}

void BottomPanel::paint(juce::Graphics& g)
{
    fillPanel(g, *this, getLocalBounds().toFloat());
}

void BottomPanel::resized()
{
    auto switchRow = getLocalBounds()
                         .reduced(widthForFont(*this, Metrics::kGap))
                         .removeFromTop(widthForFont(*this, Metrics::kControlHeight));
    switch_.setBounds(switchRow.removeFromLeft(switch_.preferredSize().x));
    scales_.setBounds(getLocalBounds().withTop(switchRow.getBottom()));
}

} // namespace guitarcomposer::plugin
