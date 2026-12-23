// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/Utf8Text.h"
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
    std::function<void(WindowSize)> onSizeChange;
    std::function<WindowSize()> displaySize;
    std::function<WindowSize()> minimumSize;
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
    ValueChoice<theory::SymbolStyle> symbolStyle_{
        {{.value = theory::SymbolStyle::Pop, .option = {"Pop", textOf("Cmaj7, Cm7♭5")}},
         {.value = theory::SymbolStyle::Jazz, .option = {"Jazz", textOf("CΔ7, Cø7")}}}};
    Switch secondaryNumerals_;
    SettingRow* windowSizeRow_ = nullptr;
};

} // namespace guitarcomposer::plugin
