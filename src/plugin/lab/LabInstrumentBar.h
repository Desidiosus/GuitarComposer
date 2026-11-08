// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/guitar/instrument/TuningCatalogue.h"
#include "plugin/ui/components/CapoMenu.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

namespace guitarcomposer::plugin
{

class LabInstrumentBar final : public juce::Component
{
  public:
    struct Callbacks
    {
        std::function<void(const guitar::Tuning&)> tuningChanged;
        std::function<void(std::int32_t)> capoChanged;
        std::function<void(std::int32_t maxSpan, std::int32_t maxFingers)> searchLimitsChanged;
    };

    LabInstrumentBar(const guitar::TuningCatalogue& tunings, Callbacks callbacks);

    void setProfile(const guitar::Profile& profile);
    void resized() override;
    void lookAndFeelChanged() override;

    static constexpr std::int32_t kHeight = 26;

  private:
    void showTuning(const guitar::Tuning& shown);
    void fillLimitChoices();
    void showLimits(const guitar::Profile& profile);
    void limitsEdited() const;
    void tuningChosen();
    void customTuningEdited();
    void commitCustomTuning();
    void showCustomTuningError(const juce::String& message);
    void showCustomTuningValidity();

    Callbacks callbacks_;
    guitar::Tuning currentTuning_;
    bool editingCustomTuning_ = false;
    std::vector<guitar::Tuning> choices_;
    juce::ComboBox tuning_;
    juce::TextEditor customTuning_;
    CapoMenu capo_;
    juce::ComboBox maxSpan_;
    juce::ComboBox maxFingers_;
};

} // namespace guitarcomposer::plugin
