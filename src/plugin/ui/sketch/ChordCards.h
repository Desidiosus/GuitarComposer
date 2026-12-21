// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/sketch/ScaleChips.h"

#include <cstddef>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <vector>

namespace guitarcomposer::plugin
{

class ChordCards final : public juce::Component
{
  public:
    struct Callbacks
    {
        std::function<void(const ScaleChip& chip)> clicked;
        std::function<void(const ScaleChip& chip)> dragStarted;
    };

    /// \p columns works as in layoutChipRow().
    ChordCards(Callbacks callbacks, std::size_t columns);
    ~ChordCards() override;

    void setChips(std::vector<ScaleChip> chips);

    void resized() override;

  private:
    class Card;

    Callbacks callbacks_;
    std::size_t columns_;
    std::vector<ScaleChip> chips_;
    std::vector<std::unique_ptr<Card>> cards_;
};

} // namespace guitarcomposer::plugin
