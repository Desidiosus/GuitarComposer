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

enum class StepReport : std::uint8_t
{
    AfterPause,
    AtOnce
};

class NumberStepper final : public SettingControl, juce::Timer
{
  public:
    NumberStepper(std::int32_t minimum, std::int32_t maximum, StepReport stepReport = StepReport::AfterPause);
    ~NumberStepper() override;

    std::function<void(std::int32_t)> onChange;
    void setValue(std::int32_t value);

    /// Uses \p scaledBy's font size, for a stepper that has no parent yet.
    [[nodiscard]] static juce::Point<std::int32_t> preferredSizeFor(const juce::Component& scaledBy);
    [[nodiscard]] juce::Point<std::int32_t> preferredSize() const override;
    void resized() override;
    void parentHierarchyChanged() override { resized(); }
    void lookAndFeelChanged() override { resized(); }
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;
    void timerCallback() override;

  private:
    void setClampedValue(std::int32_t value);
    void step(std::int32_t change);
    void report();

    std::int32_t minimum_;
    std::int32_t maximum_;
    std::int32_t value_;
    StepReport stepReport_;
    NumberField field_;
    IconButton decrease_;
    IconButton increase_;
};

} // namespace guitarcomposer::plugin
