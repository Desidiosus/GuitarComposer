// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/guitar/instrument/Tuning.h"
#include "plugin/ui/components/NumberField.h"
#include "plugin/ui/components/SettingControl.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace guitarcomposer::plugin
{

/// Covers at least guitar::kMinFretRangeSize frets. The whole range means no preference.
class FretRangeChoice final : public SettingControl
{
  public:
    FretRangeChoice();

    std::function<void(std::optional<guitar::FretRange>)> onChange;
    void setValue(const std::optional<guitar::FretRange>& fretRange);

    [[nodiscard]] juce::Point<std::int32_t> preferredSize() const override;
    void resized() override;
    void lookAndFeelChanged() override { resized(); }

  private:
    void setUpField(NumberField& field, std::function<void(std::int32_t)> setThumbFret);
    void commitTyped(std::int32_t fret, const std::function<void(std::int32_t)>& setThumbFret);
    void keepMinimumSize();
    void showFrets();
    void report() const;
    [[nodiscard]] std::int32_t lowFret() const;
    [[nodiscard]] std::int32_t highFret() const;
    [[nodiscard]] std::int32_t highestLowFret() const;
    [[nodiscard]] std::int32_t lowestHighFret() const;
    [[nodiscard]] bool isWholeRange() const;

    NumberField lowField_{guitar::kFretLimit};
    juce::Slider range_{juce::Slider::TwoValueHorizontal, juce::Slider::NoTextBox};
    NumberField highField_{guitar::kFretLimit};
};

} // namespace guitarcomposer::plugin
