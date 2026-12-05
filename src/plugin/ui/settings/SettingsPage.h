// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/settings/SharedUserSettings.h"
#include "plugin/ui/settings/SettingRow.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <vector>

namespace guitarcomposer::plugin
{

class SettingsPage : public juce::Component
{
  public:
    virtual void refresh();
    [[nodiscard]] std::int32_t preferredHeight() const;
    void resized() override;
    void lookAndFeelChanged() override;

  protected:
    explicit SettingsPage(SharedUserSettings& settings) : settings_(settings) {}

    void addGroup(const juce::String& heading);
    SettingRow& addRow(const juce::String& label, SettingControl& control, const juce::String& hintText);

    /// \p fieldOf is called with both const and mutable UserSettings: refresh() reads the field, onChange writes it.
    template <typename Control, typename RowHint, typename FieldOf>
    SettingRow& addRow(const juce::String& label, Control& control, const RowHint& hint, FieldOf fieldOf)
    {
        control.onChange = settings_.setterFor(fieldOf);
        refreshers_.emplace_back([this, &control, fieldOf] { control.setValue(settings_.read(fieldOf)); });
        return addOwnedRow(std::make_unique<SettingRow>(label, control, hint));
    }

  private:
    struct Entry
    {
        Component* component = nullptr;
        SettingRow* row = nullptr;
    };

    SettingRow& addOwnedRow(std::unique_ptr<SettingRow> row);
    [[nodiscard]] static std::int32_t heightOf(const Entry& entry);
    [[nodiscard]] juce::BorderSize<std::int32_t> padding() const;

    SharedUserSettings& settings_;
    std::vector<std::unique_ptr<juce::Label>> headings_;
    std::vector<std::unique_ptr<SettingRow>> rows_;
    std::vector<Entry> entries_;
    std::vector<std::function<void()>> refreshers_;
};

} // namespace guitarcomposer::plugin
