// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/DisplayOptions.h"

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class LabSettingsBar final : public juce::Component
{
  public:
    explicit LabSettingsBar(std::function<void(const theory::DisplayOptions&)> onChange);

    void setOptions(const theory::DisplayOptions& options);
    void resized() override;

  private:
    [[nodiscard]] theory::DisplayOptions collect() const;

    std::function<void(const theory::DisplayOptions&)> changed_;
    juce::ComboBox symbolStyle_;
    juce::ComboBox accidentals_;
    juce::ComboBox spelling_;
    juce::ComboBox octaves_;
    juce::ComboBox numeralReference_;
    juce::ComboBox inversionStyle_;
    juce::ToggleButton slashBass_{"Slash bass"};
    juce::ToggleButton secondaryNumerals_{"Secondaries"};
};

} // namespace guitarcomposer::plugin
