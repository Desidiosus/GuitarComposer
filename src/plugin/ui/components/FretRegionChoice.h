// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "plugin/ui/components/SettingControl.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace guitarcomposer::plugin
{

/// A fret range on a slider with two thumbs, with a typed field for each end. The range always covers at
/// least guitar::kMinRegionFrets frets. The whole range means no preference.
class FretRegionChoice final : public SettingControl
{
  public:
    FretRegionChoice();

    std::function<void(std::optional<guitar::FretRegion>)> onChange;
    void setValue(const std::optional<guitar::FretRegion>& region);

    [[nodiscard]] juce::Point<std::int32_t> preferredSize() const override;
    void resized() override;
    void lookAndFeelChanged() override;

  private:
    void setUpField(juce::Label& field, std::function<void(std::int32_t)> commitFret);
    void commitTyped(const juce::Label& field, const std::function<void(std::int32_t)>& commitFret);
    void keepMinimumSize();
    void showFrets();
    void edited() const;
    [[nodiscard]] std::int32_t lowFret() const;
    [[nodiscard]] std::int32_t highFret() const;
    [[nodiscard]] std::int32_t highestLowFret() const;
    [[nodiscard]] std::int32_t lowestHighFret() const;
    [[nodiscard]] bool isWholeRange() const;

    juce::Label lowField_;
    juce::Slider range_{juce::Slider::TwoValueHorizontal, juce::Slider::NoTextBox};
    juce::Label highField_;
};

} // namespace guitarcomposer::plugin
