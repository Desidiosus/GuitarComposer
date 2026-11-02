// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/UserSettings.h"

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class LabSettingsBar final : public juce::Component
{
  public:
    using Change = std::function<void(const ChordNameSettings& before, const ChordNameSettings& after)>;

    explicit LabSettingsBar(Change onChange);

    void setNames(const ChordNameSettings& names);
    void resized() override;

  private:
    [[nodiscard]] ChordNameSettings collect() const;
    void publish();

    Change changed_;
    ChordNameSettings shownNames_;
    juce::ComboBox symbolStyle_;
    juce::ComboBox spelling_;
    juce::ComboBox numeralReference_;
    juce::ToggleButton secondaryNumerals_{"Secondaries"};
};

} // namespace guitarcomposer::plugin
