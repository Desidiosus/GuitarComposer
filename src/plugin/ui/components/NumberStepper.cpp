// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/NumberStepper.h"

#include "plugin/ui/Theme.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kStepReportDelayMs = 400;

} // namespace

NumberStepper::NumberStepper(const std::int32_t minimum, const std::int32_t maximum)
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

void NumberStepper::setValue(const std::int32_t value)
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

juce::Point<std::int32_t> NumberStepper::preferredSize() const
{
    return {2 * widthForFont(*this, Metrics::kSmallButtonSize) + widthForFont(*this, Metrics::kStepperValueWidth),
            Metrics::kControlHeight};
}

void NumberStepper::resized()
{
    slider_.setTextBoxStyle(juce::Slider::TextBoxLeft, false, widthForFont(*this, Metrics::kStepperValueWidth),
                            getHeight());
    slider_.setBounds(getLocalBounds());
}

} // namespace guitarcomposer::plugin
