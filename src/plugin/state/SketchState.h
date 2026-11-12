// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Sketch.h"
#include "engine/theory/Catalogue.h"

#include <juce_data_structures/juce_data_structures.h>
#include <optional>

namespace guitarcomposer::plugin
{

namespace ids::sketch
{
inline const juce::Identifier kSketch{"Sketch"};
inline const juce::Identifier kScale{"Scale"};
inline const juce::Identifier kTonic{"tonic"};
inline const juce::Identifier kType{"type"};
inline const juce::Identifier kSection{"Section"};
inline const juce::Identifier kId{"id"};
inline const juce::Identifier kName{"name"};
inline const juce::Identifier kRole{"role"};
inline const juce::Identifier kMood{"Mood"};
inline const juce::Identifier kText{"text"};
inline const juce::Identifier kMeter{"Meter"};
inline const juce::Identifier kTimeSignature{"TimeSignature"};
inline const juce::Identifier kStart{"start"};
inline const juce::Identifier kNumerator{"numerator"};
inline const juce::Identifier kDenominator{"denominator"};
inline const juce::Identifier kSlot{"Slot"};
inline const juce::Identifier kLength{"length"};
inline const juce::Identifier kChord{"Chord"};
inline const juce::Identifier kNotes{"notes"};
inline const juce::Identifier kChordName{"ChordName"};
inline const juce::Identifier kRoot{"root"};
inline const juce::Identifier kIntervals{"intervals"};
inline const juce::Identifier kBass{"bass"};
inline const juce::Identifier kShape{"shape"};
inline const juce::Identifier kRepeat{"Repeat"};
inline const juce::Identifier kBody{"body"};
inline const juce::Identifier kPasses{"passes"};
inline const juce::Identifier kEnding{"Ending"};
inline const juce::Identifier kSlots{"slots"};
} // namespace ids::sketch

juce::String sectionIdText(sketch::SectionId id);
/// Nothing for text that is not a saved id, including the id of no section
std::optional<sketch::SectionId> sectionIdFrom(const juce::var& value);
juce::ValueTree sketchTree(const sketch::Sketch& sketch);
sketch::Sketch restoreSketch(const juce::ValueTree& saved, const theory::Catalogue& catalogue);

} // namespace guitarcomposer::plugin
