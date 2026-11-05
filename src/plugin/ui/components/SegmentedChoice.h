// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/SettingControl.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <ranges>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

class SegmentedChoice : public SettingControl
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
    void paintOverChildren(juce::Graphics& g) override;

  protected:
    explicit SegmentedChoice(const std::vector<Option>& options);

    void setSelectedIndex(std::int32_t index);
    virtual void selectionChanged(std::int32_t index) = 0;

  private:
    class Segment final : public juce::Button
    {
      public:
        Segment(const Option& option, bool hasDivider);

        [[nodiscard]] std::int32_t preferredWidth() const;
        [[nodiscard]] bool hasExamples() const { return examples_.isNotEmpty(); }

      protected:
        void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;

      private:
        juce::String examples_;
        bool hasDivider_;
    };

    void segmentClicked(std::int32_t index);

    std::vector<std::unique_ptr<Segment>> segments_;
    std::int32_t selected_ = 0;
};

template <typename Value> class ValueChoice final : public SegmentedChoice
{
  public:
    struct Entry
    {
        Value value;
        Option option;
    };

    explicit ValueChoice(const std::vector<Entry>& entries)
        : SegmentedChoice(entries | std::views::transform(&Entry::option) | std::ranges::to<std::vector>()),
          values_(entries | std::views::transform(&Entry::value) | std::ranges::to<std::vector>())
    {
    }

    std::function<void(Value)> onChange;

    void setSelected(const Value value)
    {
        setSelectedIndex(static_cast<std::int32_t>(std::ranges::find(values_, value) - values_.begin()));
    }

  protected:
    void selectionChanged(const std::int32_t index) override
    {
        if (onChange)
        {
            onChange(values_.at(static_cast<std::size_t>(index)));
        }
    }

  private:
    std::vector<Value> values_;
};

} // namespace guitarcomposer::plugin
