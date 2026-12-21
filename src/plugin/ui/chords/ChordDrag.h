// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/Chord.h"
#include "plugin/chords/ChordText.h"

#include <juce_core/juce_core.h>
#include <span>
#include <vector>

namespace guitarcomposer::plugin
{

struct DraggedChord
{
    progression::Chord chord;
    SlotText text;
};

juce::var chordDragDescription(std::vector<DraggedChord> chords);
/// The chords live as long as \p description.
std::span<const DraggedChord> draggedChordsIn(const juce::var& description);
std::vector<progression::Chord> chordsOf(std::span<const DraggedChord> chords);

} // namespace guitarcomposer::plugin
