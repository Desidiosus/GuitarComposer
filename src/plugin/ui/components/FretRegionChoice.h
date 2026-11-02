// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Profile.h"
#include "plugin/ui/components/SettingControl.h"

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace guitarcomposer::plugin
{

// A fret range on a slider with two thumbs, with a typed field for each end. The range always covers at
// least guitar::kMinRegionFrets frets. The whole range means no preference.
class FretRegionChoice final : public SettingControl
{
  public:
    FretRegionChoice();

    std::function<void(std::optional<guitar::FretRegion>)> onChange;
    void setRegion(const std::optional<guitar::FretRegion>& region);

    [[nodiscard]] juce::Point<int> preferredSize() const override;
    void resized() override;
    void lookAndFeelChanged() override;

  private:
    void setUpField(juce::Label& field, std::function<void(int)> commitFret);
    void commitTyped(const juce::Label& field, const std::function<void(int)>& commitFret);
    void keepMinimumSize();
    void showFrets();
    void edited() const;
    [[nodiscard]] int lowFret() const;
    [[nodiscard]] int highFret() const;
    [[nodiscard]] int highestLowFret() const;
    [[nodiscard]] int lowestHighFret() const;
    [[nodiscard]] bool isWholeRange() const;

    juce::Label lowField_;
    juce::Slider range_{juce::Slider::TwoValueHorizontal, juce::Slider::NoTextBox};
    juce::Label highField_;
};

} // namespace guitarcomposer::plugin
