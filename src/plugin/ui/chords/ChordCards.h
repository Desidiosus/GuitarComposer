// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/Chord.h"
#include "plugin/chords/ScaleChips.h"
#include "plugin/chords/ScaleFit.h"
#include "plugin/ui/chords/ChordDrag.h"
#include "plugin/ui/components/NumeralPaint.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace guitarcomposer::plugin
{

struct ChipFace
{
    ScaleFit fit = ScaleFit::Inside;
    const juce::String& name;
    const ShapedNumeral& numeral;
};

void paintChordChip(juce::Graphics& g, const juce::Component& component, juce::Rectangle<std::int32_t> area,
                    const ChipFace& face, bool hovered);

bool canStartChipDrag(juce::Component& source, const juce::MouseEvent& event);
/// \p faces are painted side by side at the size of \p grabbedChipArea.
/// The pointer stays on the face at \p grabbedChipIndex, at the point where the mouse button went down.
void startChipDrag(juce::Component& source, std::vector<DraggedChord> chords, std::span<const ChipFace> faces,
                   std::size_t grabbedChipIndex, juce::Rectangle<std::int32_t> grabbedChipArea,
                   juce::Point<std::int32_t> mouseDownPosition);

class ChordCards final : public juce::Component
{
  public:
    struct Callbacks
    {
        std::function<void(const ScaleChip& chip)> onClick;
        std::function<progression::Chord(const ScaleChip& chip)> chordOf;
        std::function<void()> onDragStart;
        std::function<void(std::optional<progression::Chord> chord)> onHoveredChordChange;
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
