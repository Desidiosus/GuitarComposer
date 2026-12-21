// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/SettingControl.h"
#include "plugin/ui/components/SingleChoice.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

class SegmentedChoice : public SingleChoice<SettingControl>
{
  public:
    struct Option
    {
        // ReSharper disable once CppNonExplicitConvertingConstructor
        Option(juce::String optionName, juce::String optionExamples = {})
            : name(std::move(optionName)), examples(std::move(optionExamples))
        {
        }

        juce::String name;
        juce::String examples;
    };

    [[nodiscard]] juce::Point<std::int32_t> preferredSize() const override;
    void resized() override;
    void lookAndFeelChanged() override { resized(); }
    void paint(juce::Graphics& g) override;

  protected:
    explicit SegmentedChoice(const std::vector<Option>& options);

  private:
    class Segment final : public juce::Button
    {
      public:
        explicit Segment(const Option& option);

        [[nodiscard]] std::int32_t preferredWidth() const;
        [[nodiscard]] bool hasExamples() const { return examples_.isNotEmpty(); }

      protected:
        void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;
        void buttonStateChanged() override;

      private:
        [[nodiscard]] juce::Colour textColour(bool isMouseOver) const;
        void paintFocusLine(juce::Graphics& g) const;
        void paintTwoLines(juce::Graphics& g) const;

        juce::String examples_;
    };

    [[nodiscard]] juce::Rectangle<std::int32_t> segmentsArea() const;

    std::vector<std::unique_ptr<Segment>> segments_;
};

} // namespace guitarcomposer::plugin
