// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Hint.h"
#include "plugin/ui/components/SettingControl.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

// A label on the left and a control at its own size on the right, never stretched across the row.
class SettingRow final : public juce::Component
{
  public:
    SettingRow(const juce::String& label, SettingControl& control, const Hint& hint);
    SettingRow(const juce::String& label, SettingControl& control, const juce::String& hintText);

    [[nodiscard]] int preferredHeight() const;
    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

  private:
    juce::Label label_;
    SettingControl& control_;
};

} // namespace guitarcomposer::plugin
