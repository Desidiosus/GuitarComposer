// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Profile.h"
#include "engine/guitar/TuningCatalogue.h"
#include "plugin/UserSettings.h"
#include "plugin/lab/DifficultyFilter.h"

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
        std::function<void(int)> capoChanged;
        std::function<void(const HandSettings& before, const HandSettings& after)> handChanged;
        std::function<void(bool)> leftHandedChanged;
    };

    LabInstrumentBar(const guitar::TuningCatalogue& tunings, Callbacks changeCallbacks);

    void setProfile(const guitar::Profile& profile);
    void setLeftHanded(bool leftHanded);
    void resized() override;
    void lookAndFeelChanged() override;

    static constexpr int kRowHeight = 26;
    static int preferredHeight();

  private:
    void showTuning(const guitar::Tuning& shown);
    void fillCapoChoices(int highestCapo);
    void fillLimitChoices();
    void showLimits(const guitar::Profile& profile);
    void limitsEdited();
    void tuningChosen();
    void customTuningEdited();
    void commitCustomTuning();
    void showCustomTuningError(const juce::String& message);
    void showCustomTuningValidity();

    Callbacks callbacks_;
    guitar::Profile current_;
    bool editingCustomTuning_ = false;
    std::vector<guitar::Tuning> choices_;
    juce::ComboBox tuning_;
    juce::TextEditor customTuning_;
    juce::ComboBox capo_;
    juce::ToggleButton leftHanded_{"Left-handed"};
    juce::ComboBox highestFret_;
    juce::ComboBox maxSpan_;
    juce::ComboBox maxFingers_;
    juce::ComboBox style_;
    DifficultyFilter difficulty_;
    juce::ToggleButton partial_{"Partial shapes"};
    juce::ToggleButton region_{"Fret region"};
    juce::ComboBox regionLow_;
    juce::ComboBox regionHigh_;
};

} // namespace guitarcomposer::plugin
