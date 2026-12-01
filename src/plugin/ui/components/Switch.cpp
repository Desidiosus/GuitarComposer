// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/Switch.h"

#include "plugin/ui/Theme.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kKnobInset = 2;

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
    return {Metrics::kSwitchWidth, Metrics::kSwitchHeight};
}

void Switch::Track::paintButton(juce::Graphics& g, bool, bool)
{
    const auto& palette = paletteOf(*this);
    const auto track = getLocalBounds().toFloat();
    const bool on = getToggleState();
    const float radius = track.getHeight() / 2;
    g.setColour(on ? palette.choiceOn : palette.control);
    g.fillRoundedRectangle(track, radius);
    const float knobSize = track.getHeight() - 2 * kKnobInset;
    const float knobX = on ? track.getRight() - kKnobInset - knobSize : track.getX() + kKnobInset;
    g.setColour(on ? palette.onChoiceOn : palette.switchKnobOff);
    g.fillEllipse(knobX, track.getY() + kKnobInset, knobSize, knobSize);
    if (hasKeyboardFocus(false))
    {
        g.setColour(palette.focus);
        g.drawRoundedRectangle(track.reduced(0.5f), radius, 1.0f);
    }
}

} // namespace guitarcomposer::plugin
