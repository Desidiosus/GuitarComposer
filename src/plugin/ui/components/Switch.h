// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/SettingControl.h"

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class Switch final : public SettingControl
{
  public:
    Switch();

    std::function<void(bool)> onChange;
    void setOn(bool on);

    [[nodiscard]] juce::Point<int> preferredSize() const override;
    void resized() override { track_.setBounds(getLocalBounds()); }

  private:
    class Track final : public juce::ToggleButton
    {
      public:
        using ToggleButton::ToggleButton;

      protected:
        void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;
    };

    Track track_;
};

} // namespace guitarcomposer::plugin
