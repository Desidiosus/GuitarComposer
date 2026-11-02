// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/WindowSizing.h"
#include "plugin/ui/components/SettingControl.h"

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

    [[nodiscard]] juce::Point<int> preferredSize() const override;
    void resized() override;

  private:
    class Menu final : public juce::ComboBox
    {
      public:
        std::function<void(int)> onPick;
        void showPopup() override;
    };

    void picked(int id) const;
    void showNearest();

    Menu menu_;
    std::vector<WindowSize> offered_;
    WindowSize current_;
};

} // namespace guitarcomposer::plugin
