// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/NumberStepper.h"

#include "plugin/ui/Theme.h"

namespace guitarcomposer::plugin
{

namespace
{

constexpr int kStepReportDelayMs = 400;

} // namespace

NumberStepper::NumberStepper(const int minimum, const int maximum)
{
    slider_.setRange(minimum, maximum, 1);
    slider_.onValueChange = [this] { startTimer(kStepReportDelayMs); };
    addAndMakeVisible(slider_);
}

NumberStepper::~NumberStepper()
{
    if (isTimerRunning())
    {
        report();
    }
}

void NumberStepper::setValue(const int value)
{
    if (!isTimerRunning())
    {
        slider_.setValue(value, juce::dontSendNotification);
    }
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
        onChange(juce::roundToInt(slider_.getValue()));
    }
}

juce::Point<int> NumberStepper::preferredSize() const
{
    return {2 * widthForFont(*this, Metrics::kSmallButtonSize) +
                widthForFont(*this, Metrics::kStepperValueWidth),
            Metrics::kControlHeight};
}

void NumberStepper::resized()
{
    slider_.setTextBoxStyle(juce::Slider::TextBoxLeft, false,
                            widthForFont(*this, Metrics::kStepperValueWidth), getHeight());
    slider_.setBounds(getLocalBounds());
}

} // namespace guitarcomposer::plugin
