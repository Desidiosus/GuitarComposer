// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/NoteEvent.h"
#include "engine/session/Session.h"
#include "engine/theory/Catalogue.h"

#include <juce_data_structures/juce_data_structures.h>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

namespace ids::session
{
inline const juce::Identifier kSession{"Session"};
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
inline const juce::Identifier kFirstEnding{"firstEnding"};
inline const juce::Identifier kRecording{"Recording"};
inline const juce::Identifier kRecordedNote{"Note"};
inline const juce::Identifier kNoteNumber{"note"};
inline const juce::Identifier kVelocity{"velocity"};
} // namespace ids::session

juce::String sectionIdText(session::SectionId id);
/// Also nothing for the saved id of no section
std::optional<session::SectionId> sectionIdFrom(const juce::var& value);
juce::ValueTree sessionTree(const session::Session& session);
session::Session restoreSession(const juce::ValueTree& saved, const theory::Catalogue& catalogue);
juce::ValueTree recordingTree(const std::vector<analysis::NoteEvent>& notes);
std::vector<analysis::NoteEvent> restoreRecording(const juce::ValueTree& saved);

} // namespace guitarcomposer::plugin
