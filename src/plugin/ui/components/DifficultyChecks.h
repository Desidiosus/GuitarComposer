// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "plugin/guitar/DifficultyLabels.h"
#include "plugin/ui/components/CheckRow.h"
#include "plugin/ui/components/SettingControl.h"

#include <array>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class DifficultyChecks final : public SettingControl
{
  public:
    DifficultyChecks();

    std::function<void(guitar::DifficultySet)> onChange;
    void setValue(guitar::DifficultySet chosen);

    [[nodiscard]] juce::Point<std::int32_t> preferredSize() const override;
    [[nodiscard]] juce::Rectangle<std::int32_t> boundsAround(juce::Rectangle<std::int32_t> shape) const override;
    void resized() override;
    void lookAndFeelChanged() override { resized(); }

  private:
    void toggle(guitar::Difficulty level);
    [[nodiscard]] std::int32_t rowHeight() const;
    [[nodiscard]] std::int32_t rowGap() const;

    std::array<CheckRow, kDifficultyLabels.size()> rows_;
    guitar::DifficultySet chosen_;
};

} // namespace guitarcomposer::plugin
