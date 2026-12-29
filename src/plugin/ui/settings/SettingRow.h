// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Hint.h"
#include "plugin/ui/Metrics.h"
#include "plugin/ui/components/SettingControl.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class SettingRow final : public juce::Component
{
  public:
    SettingRow(const juce::String& label, SettingControl& control, const Hint& hint,
               std::int32_t labelColumnWidth = Metrics::kLabelColumnWidth);
    SettingRow(const juce::String& label, SettingControl& control, const juce::String& hintText,
               std::int32_t labelColumnWidth = Metrics::kLabelColumnWidth);

    [[nodiscard]] std::int32_t preferredWidth() const;
    [[nodiscard]] std::int32_t preferredHeight() const;
    void resized() override;
    void lookAndFeelChanged() override;
    void parentHierarchyChanged() override;

  private:
    juce::Label label_;
    SettingControl& control_;
    std::int32_t labelColumnWidth_;
};

} // namespace guitarcomposer::plugin
