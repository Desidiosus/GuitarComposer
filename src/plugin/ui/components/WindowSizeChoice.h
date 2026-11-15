// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/settings/WindowSizing.h"
#include "plugin/ui/components/SettingControl.h"
#include "plugin/ui/components/ValueMenu.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

namespace guitarcomposer::plugin
{

/// Shows the offered size nearest the window's own. Picking any size resizes the window to it.
class WindowSizeChoice final : public SettingControl
{
  public:
    explicit WindowSizeChoice(std::function<void(WindowSize)> choose);

    void setOffered(const std::vector<WindowSize>& offered);
    void setCurrent(WindowSize current);

    [[nodiscard]] juce::Point<std::int32_t> preferredSize() const override;
    void resized() override;

  private:
    class Menu final : public ValueMenu<WindowSize>
    {
      public:
        void showPopup() override;
    };

    void showNearest();

    Menu menu_;
    std::vector<WindowSize> offered_;
    WindowSize current_;
};

} // namespace guitarcomposer::plugin
