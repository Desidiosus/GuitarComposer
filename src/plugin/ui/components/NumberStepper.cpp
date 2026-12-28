// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/NumberStepper.h"

#include "BinaryData.h"
#include "plugin/ui/Theme.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kStepReportDelayMs = 400;
constexpr std::int32_t kRepeatDelayMs = 300;
constexpr std::int32_t kRepeatIntervalMs = 100;

} // namespace

NumberStepper::NumberStepper(const std::int32_t minimum, const std::int32_t maximum, const StepReport stepReport)
    : minimum_(minimum), maximum_(maximum), value_(minimum), stepReport_(stepReport), field_(maximum),
      decrease_("Decrease", iconPath(BinaryData::remove_svg, BinaryData::remove_svgSize), kSmallIconButtonStyle),
      increase_("Increase", iconPath(BinaryData::add_svg, BinaryData::add_svgSize), kSmallIconButtonStyle)
{
    field_.onNumberChange = [this](const std::int32_t typed)
    {
        setClampedValue(typed);
        report();
    };
    field_.onWheelStep = [this](const std::int32_t change) { step(change); };
    addAndMakeVisible(field_);
    for (auto [button, change] : {std::pair{&decrease_, -1}, std::pair{&increase_, 1}})
    {
        button->setRepeatSpeed(kRepeatDelayMs, kRepeatIntervalMs);
        button->onClick = [this, change] { step(change); };
        disableClickFocus(*button);
        addAndMakeVisible(*button);
    }
    setClampedValue(value_);
}

NumberStepper::~NumberStepper()
{
    if (isTimerRunning())
    {
        report();
    }
}

void NumberStepper::setValue(const std::int32_t value)
{
    if (!isTimerRunning())
    {
        setClampedValue(value);
    }
}

void NumberStepper::setClampedValue(const std::int32_t value)
{
    value_ = std::clamp(value, minimum_, maximum_);
    field_.setNumber(value_);
    decrease_.setEnabled(value_ > minimum_);
    increase_.setEnabled(value_ < maximum_);
}

void NumberStepper::step(const std::int32_t change)
{
    field_.hideEditor(false);
    setClampedValue(value_ + change);
    if (stepReport_ == StepReport::AtOnce)
    {
        report();
        return;
    }
    startTimer(kStepReportDelayMs);
}

void NumberStepper::mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    field_.mouseWheelMove(event, wheel);
}

void NumberStepper::timerCallback()
{
    report();
}

void NumberStepper::report()
{
    stopTimer();
    if (onChange)
    {
        onChange(value_);
    }
}

juce::Point<std::int32_t> NumberStepper::preferredSizeFor(const juce::Component& scaledBy)
{
    return {scaledToFont(scaledBy, Metrics::kNumberFieldWidth) + scaledToFont(scaledBy, Metrics::kNumberButtonsGap) +
                2 * scaledToFont(scaledBy, Metrics::kSmallButtonSize),
            scaledToFont(scaledBy, Metrics::kControlHeight)};
}

juce::Point<std::int32_t> NumberStepper::preferredSize() const
{
    return preferredSizeFor(*this);
}

void NumberStepper::resized()
{
    auto area = getLocalBounds();
    field_.setBounds(area.removeFromLeft(scaledToFont(*this, Metrics::kNumberFieldWidth)));
    area.removeFromLeft(scaledToFont(*this, Metrics::kNumberButtonsGap));
    const std::int32_t buttonWidth = scaledToFont(*this, Metrics::kSmallButtonSize);
    decrease_.setBounds(area.removeFromLeft(buttonWidth));
    increase_.setBounds(area.removeFromLeft(buttonWidth));
}

} // namespace guitarcomposer::plugin
