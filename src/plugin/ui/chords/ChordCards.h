// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/chords/ScaleChips.h"
#include "plugin/chords/ScaleFit.h"
#include "plugin/ui/components/NumeralPaint.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <vector>

namespace guitarcomposer::plugin
{

struct ChipFace
{
    ScaleFit fit = ScaleFit::Inside;
    const juce::String& name;
    const ShapedNumeral& numeral;
};

/// A name too wide for the chip takes a smaller font.
void paintChordChip(juce::Graphics& g, const juce::Component& component, juce::Rectangle<std::int32_t> area,
                    const ChipFace& face, bool hovered);

class ChordCards final : public juce::Component
{
  public:
    struct Callbacks
    {
        std::function<void(const ScaleChip& chip)> onClick;
        std::function<void(const ScaleChip& chip)> onDragStart;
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
