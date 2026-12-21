// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/Switch.h"

#include "plugin/ui/Depth.h"
#include "plugin/ui/Theme.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

Switch::Switch()
{
    track_.onClick = [this]
    {
        if (onChange)
        {
            onChange(track_.getToggleState());
        }
    };
    addAndMakeVisible(track_);
}

void Switch::setValue(const bool on)
{
    track_.setToggleState(on, juce::dontSendNotification);
}

juce::Point<std::int32_t> Switch::preferredSize() const
{
    return {scaledToFont(*this, Metrics::kSwitchWidth), scaledToFont(*this, Metrics::kSwitchHeight)};
}

juce::Rectangle<std::int32_t> Switch::boundsAround(const juce::Rectangle<std::int32_t> shape) const
{
    return shape.expanded(Metrics::kFocusRingOutset);
}

void Switch::Track::paintButton(juce::Graphics& g, bool, bool)
{
    const auto& palette = paletteOf(*this);
    const auto track = getLocalBounds().reduced(Metrics::kFocusRingOutset).toFloat();
    const bool on = getToggleState();
    paintSunkenTrack(g, palette, track, on ? palette.choiceOn : palette.sunken);
    const float knobSize = track.getHeight() * Metrics::kSwitchKnobSize / Metrics::kSwitchHeight;
    const float knobInset = (track.getHeight() - knobSize) / 2;
    auto knobArea = track.reduced(knobInset);
    if (on)
    {
        paintRaisedKnob(g, palette, knobArea.removeFromRight(knobSize), palette.onChoiceOn);
    }
    else
    {
        g.setColour(palette.switchKnobOff);
        g.fillEllipse(knobArea.removeFromLeft(knobSize));
    }
    if (hasKeyboardFocus(false))
    {
        drawFocusRingAround(g, palette, track, track.getHeight() / 2);
    }
}

} // namespace guitarcomposer::plugin
