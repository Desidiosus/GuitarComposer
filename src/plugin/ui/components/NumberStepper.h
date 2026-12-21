// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/IconButton.h"
#include "plugin/ui/components/NumberField.h"
#include "plugin/ui/components/SettingControl.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class NumberStepper final : public SettingControl, juce::Timer
{
  public:
    NumberStepper(std::int32_t minimum, std::int32_t maximum);
    ~NumberStepper() override;

    std::function<void(std::int32_t)> onChange;
    void setValue(std::int32_t value);

    [[nodiscard]] juce::Point<std::int32_t> preferredSize() const override;
    void resized() override;
    void lookAndFeelChanged() override { resized(); }
    void timerCallback() override;

  private:
    void show(std::int32_t value);
    void step(std::int32_t change);
    void report();

    std::int32_t minimum_;
    std::int32_t maximum_;
    std::int32_t value_;
    NumberField field_;
    IconButton decrease_;
    IconButton increase_;
};

} // namespace guitarcomposer::plugin
