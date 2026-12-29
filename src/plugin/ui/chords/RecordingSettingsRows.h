// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/DetectionMode.h"
#include "plugin/settings/SharedUserSettings.h"
#include "plugin/ui/components/Switch.h"
#include "plugin/ui/components/ValueChoice.h"
#include "plugin/ui/settings/SettingRow.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class RecordingSettingsRows final : public juce::Component
{
  public:
    explicit RecordingSettingsRows(SharedUserSettings& userSettings);

    void resized() override;
    void parentHierarchyChanged() override;

  private:
    ValueChoice<analysis::DetectionMode> detectionMode_{
        {{.value = analysis::DetectionMode::Simple, .option = {"Simple"}},
         {.value = analysis::DetectionMode::Complex, .option = {"Complex"}}}};
    Switch playAsGuitarChords_;
    SettingRow detectionModeRow_;
    SettingRow playAsGuitarChordsRow_;
};

} // namespace guitarcomposer::plugin
