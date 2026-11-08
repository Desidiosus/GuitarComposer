// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/settings/WindowSizing.h"
#include "plugin/ui/components/SettingControl.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

namespace guitarcomposer::plugin
{

// Shows the offered size nearest the window's own. Picking any size resizes the window to it.
class WindowSizeChoice final : public SettingControl
{
  public:
    WindowSizeChoice();

    std::function<void(WindowSize)> onChoose;
    void setOffered(const std::vector<WindowSize>& offered);
    void setCurrent(WindowSize current);

    [[nodiscard]] juce::Point<std::int32_t> preferredSize() const override;
    void resized() override;

  private:
    class Menu final : public juce::ComboBox
    {
      public:
        std::function<void(std::int32_t)> onPick;
        void showPopup() override;
    };

    void picked(std::int32_t id) const;
    void showNearest();

    Menu menu_;
    std::vector<WindowSize> offered_;
    WindowSize current_;
};

} // namespace guitarcomposer::plugin
