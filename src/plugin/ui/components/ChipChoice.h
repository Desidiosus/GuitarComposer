// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/Chip.h"
#include "plugin/ui/components/SingleChoice.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <vector>

namespace guitarcomposer::plugin
{

class ChipChoice : public SingleChoice<juce::Component>
{
  public:
    using Option = juce::String;

    [[nodiscard]] std::int32_t heightFor(std::int32_t width) const;
    void resized() override;
    void lookAndFeelChanged() override { resized(); }

  protected:
    explicit ChipChoice(const std::vector<Option>& options);

  private:
    [[nodiscard]] std::vector<juce::Rectangle<std::int32_t>> chipBounds(std::int32_t rowWidth) const;

    std::vector<std::unique_ptr<ToggleChip>> chips_;
};

} // namespace guitarcomposer::plugin
