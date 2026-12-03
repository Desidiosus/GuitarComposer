// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "plugin/guitar/DifficultyLabels.h"
#include "plugin/ui/components/Chip.h"
#include "plugin/ui/components/SettingControl.h"

#include <array>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

namespace guitarcomposer::plugin
{

class DifficultyChips final : public SettingControl
{
  public:
    DifficultyChips();

    std::function<void(guitar::DifficultySet)> onChange;
    void setValue(guitar::DifficultySet chosen);

    [[nodiscard]] juce::Point<std::int32_t> preferredSize() const override;
    void resized() override;
    void lookAndFeelChanged() override { resized(); }

  private:
    void toggle(guitar::Difficulty level);
    [[nodiscard]] std::vector<juce::Rectangle<std::int32_t>> chipBounds() const;

    std::array<ToggleChip, kDifficultyLabels.size()> chips_;
    guitar::DifficultySet chosen_;
};

} // namespace guitarcomposer::plugin
