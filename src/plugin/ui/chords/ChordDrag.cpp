// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/ChordDrag.h"

#include <ranges>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

class DraggedChords final : public juce::ReferenceCountedObject
{
  public:
    explicit DraggedChords(std::vector<DraggedChord> chords) : chords_(std::move(chords)) {}

    [[nodiscard]] std::span<const DraggedChord> chords() const { return chords_; }

  private:
    std::vector<DraggedChord> chords_;
};

} // namespace

juce::var chordDragDescription(std::vector<DraggedChord> chords)
{
    return {new DraggedChords(std::move(chords))};
}

std::span<const DraggedChord> draggedChordsIn(const juce::var& description)
{
    if (const auto* dragged = dynamic_cast<const DraggedChords*>(description.getObject()))
    {
        return dragged->chords();
    }
    return {};
}

std::vector<progression::Chord> chordsOf(const std::span<const DraggedChord> chords)
{
    return chords | std::views::transform(&DraggedChord::chord) | std::ranges::to<std::vector>();
}

} // namespace guitarcomposer::plugin
