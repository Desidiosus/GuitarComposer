// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/settings/SharedUserSettings.h"
#include "plugin/ui/components/Switch.h"
#include "plugin/ui/components/ValueChoice.h"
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

    void refresh() override;
    void refreshCurrentSize();

  private:
    void refreshWindowSizes();

    WindowControls window_;
    WindowSizeChoice windowSize_;
    ValueChoice<std::int32_t> fontSize_;
    ValueChoice<ColourTheme> theme_{
        {{.value = ColourTheme::Dark, .option = {"Dark"}}, {.value = ColourTheme::Light, .option = {"Light"}}}};
    Switch statusBar_;
    SettingRow& windowSizeRow_;
};

} // namespace guitarcomposer::plugin
