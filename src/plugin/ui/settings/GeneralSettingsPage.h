// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/settings/SharedUserSettings.h"
#include "plugin/ui/components/SegmentedChoice.h"
#include "plugin/ui/components/Switch.h"
#include "plugin/ui/components/WindowSizeChoice.h"
#include "plugin/ui/settings/SettingsPage.h"

#include <cstdint>
#include <functional>

namespace guitarcomposer::plugin
{

struct WindowControls
{
    std::function<void(WindowSize)> chooseSize;
    std::function<WindowSize()> displaySize;
    std::function<WindowSize()> currentSize;
};

class GeneralSettingsPage final : public SettingsPage
{
  public:
    GeneralSettingsPage(SharedUserSettings& settings, WindowControls window);

    void refresh();
    void refreshCurrentSize();

  private:
    void refreshWindowSizes();

    SharedUserSettings& settings_;
    WindowControls window_;
    WindowSizeChoice windowSize_;
    ValueChoice<std::int32_t> fontSize_;
    ValueChoice<ColourTheme> theme_{
        {{.value = ColourTheme::Dark, .option = {"Dark"}}, {.value = ColourTheme::Light, .option = {"Light"}}}};
    Switch statusBar_;
    SettingRow windowSizeRow_{"Window size", windowSize_,
                              "Resizes the plugin window. You can also drag the window's edge."};
    SettingRow fontSizeRow_{"Font size", fontSize_, "Makes the text bigger or smaller."};
    SettingRow themeRow_{"Theme", theme_, "Dark or light colours."};
    SettingRow statusBarRow_{"Status bar", statusBar_, "Shows a short hint here for whatever you point at."};
};

} // namespace guitarcomposer::plugin
