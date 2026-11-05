// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Profile.h"
#include "plugin/DifficultyLabels.h"
#include "plugin/ui/components/SettingControl.h"

#include <array>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

// A chip per difficulty, toggled on their own. The last chip that is on can't be turned off.
class DifficultyChips final : public SettingControl
{
  public:
    DifficultyChips();

    std::function<void(guitar::DifficultySet)> onChange;
    void setChosen(guitar::DifficultySet chosen);

    [[nodiscard]] juce::Point<std::int32_t> preferredSize() const override;
    void resized() override;
    void lookAndFeelChanged() override { resized(); }

  private:
    class Chip final : public juce::ToggleButton
    {
      protected:
        void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;
    };

    void toggled(Chip& chip) const;
    [[nodiscard]] std::int32_t chipWidth(const Chip& chip) const;

    std::array<Chip, kDifficultyLabels.size()> chips_;
};

} // namespace guitarcomposer::plugin
