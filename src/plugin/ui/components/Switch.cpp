// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/Switch.h"

#include "plugin/ui/Depth.h"
#include "plugin/ui/Theme.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kFocusRingReach = Metrics::kFocusRingGap + static_cast<std::int32_t>(Metrics::kOutlineWidth);

} // namespace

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
    return {widthForFont(*this, Metrics::kSwitchWidth), widthForFont(*this, Metrics::kSwitchHeight)};
}

juce::Rectangle<std::int32_t> Switch::boundsAround(const juce::Rectangle<std::int32_t> shape) const
{
    return shape.expanded(kFocusRingReach);
}

void Switch::Track::paintButton(juce::Graphics& g, bool, bool)
{
    const auto& palette = paletteOf(*this);
    const auto track = getLocalBounds().reduced(kFocusRingReach).toFloat();
    const bool on = getToggleState();
    paintSunkenTrack(g, palette, track, on ? palette.choiceOn : palette.well);
    const float knobSize = track.getHeight() * Metrics::kSwitchKnobSize / Metrics::kSwitchHeight;
    const float knobInset = (track.getHeight() - knobSize) / 2;
    auto knobLane = track.reduced(knobInset);
    if (on)
    {
        paintRaisedKnob(g, palette, knobLane.removeFromRight(knobSize), palette.onChoiceOn);
    }
    else
    {
        g.setColour(palette.switchKnobOff);
        g.fillEllipse(knobLane.removeFromLeft(knobSize));
    }
    if (hasKeyboardFocus(false))
    {
        const float ringOffset = Metrics::kFocusRingGap + Metrics::kOutlineWidth / 2;
        g.setColour(palette.focus);
        g.drawRoundedRectangle(track.expanded(ringOffset), track.getHeight() / 2 + ringOffset, Metrics::kOutlineWidth);
    }
}

} // namespace guitarcomposer::plugin
