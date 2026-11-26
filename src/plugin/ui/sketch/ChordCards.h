// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/sketch/ScaleChips.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <vector>

namespace guitarcomposer::plugin
{

inline constexpr std::int32_t kChordCardGap = 4;

class ChordCards final : public juce::Component
{
  public:
    struct Callbacks
    {
        std::function<void(const ScaleChip& chip)> clicked;
        std::function<void(const ScaleChip& chip)> dragStarted;
    };

    explicit ChordCards(Callbacks callbacks);
    ~ChordCards() override;

    void setChips(std::vector<ScaleChip> chips);

    void resized() override;

  private:
    class Card;

    Callbacks callbacks_;
    std::vector<ScaleChip> chips_;
    std::vector<std::unique_ptr<Card>> cards_;
};

} // namespace guitarcomposer::plugin
