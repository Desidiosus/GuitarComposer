// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/SingleChoice.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <vector>

namespace guitarcomposer::plugin
{

/// A row of chips, wrapping onto more rows when narrow, with exactly one chip chosen.
class ChipChoice : public SingleChoice<juce::Component>
{
  public:
    using Option = juce::String;

    [[nodiscard]] std::int32_t heightFor(std::int32_t width) const;
    void resized() override;

  protected:
    explicit ChipChoice(const std::vector<Option>& options);

  private:
    class Chip final : public juce::Button
    {
      public:
        explicit Chip(const juce::String& name);

      protected:
        void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;
    };

    [[nodiscard]] std::vector<juce::Rectangle<std::int32_t>> chipBounds(std::int32_t rowWidth) const;

    std::vector<std::unique_ptr<Chip>> chips_;
};

} // namespace guitarcomposer::plugin
