// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/settings/SettingRow.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <vector>

namespace guitarcomposer::plugin
{

// Rows stacked under optional group headings.
class SettingsPage : public juce::Component
{
  public:
    [[nodiscard]] int preferredHeight() const;
    void resized() override;
    void lookAndFeelChanged() override;

  protected:
    void addGroup(const juce::String& heading);
    void addRow(SettingRow& row);

  private:
    struct Entry
    {
        juce::Component* component = nullptr;
        SettingRow* row = nullptr;
    };

    [[nodiscard]] static int heightOf(const Entry& entry);

    std::vector<std::unique_ptr<juce::Label>> headings_;
    std::vector<Entry> entries_;
};

} // namespace guitarcomposer::plugin
