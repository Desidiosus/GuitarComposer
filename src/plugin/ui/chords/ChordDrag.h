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
std::span<const DraggedChord> draggedChordsIn(const juce::var& description);

} // namespace guitarcomposer::plugin
