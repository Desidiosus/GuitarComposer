// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/SettingControl.h"

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class NumberStepper final : public SettingControl, juce::Timer
{
  public:
    NumberStepper(int minimum, int maximum);
    ~NumberStepper() override;

    std::function<void(int)> onChange;
    void setValue(int value);

    [[nodiscard]] juce::Point<int> preferredSize() const override;
    void resized() override;
    void lookAndFeelChanged() override { resized(); }
    void timerCallback() override;

  private:
    void report();

    juce::Slider slider_{juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft};
};

} // namespace guitarcomposer::plugin
