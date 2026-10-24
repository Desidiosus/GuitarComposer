// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/TuningCatalogue.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/Constants.h"
#include "engine/theory/DisplayOptions.h"
#include "plugin/StateValues.h"

#include <cstddef>
#include <cstdint>
#include <juce_data_structures/juce_data_structures.h>
#include <optional>

namespace guitarcomposer::plugin
{

namespace ids
{
inline const juce::Identifier kState{"GuitarComposerState"};
inline const juce::Identifier kFormatVersion{"formatVersion"};
inline const juce::Identifier kPreferences{"Preferences"};
inline const juce::Identifier kLab{"Lab"};
inline const juce::Identifier kNotesInput{"notesInput"};
inline const juce::Identifier kChordInput{"chordInput"};
inline const juce::Identifier kNameNotesSelection{"nameNotesSelection"};
inline const juce::Identifier kScaleTonic{"scaleTonic"};
inline const juce::Identifier kScaleId{"scaleId"};
inline const juce::Identifier kScaleStack{"scaleStack"};
inline const juce::Identifier kScaleDegree{"scaleDegree"};
inline const juce::Identifier kRomanTonic{"romanTonic"};
inline const juce::Identifier kRomanScale{"romanScale"};
inline const juce::Identifier kRomanNumerals{"romanNumerals"};
inline const juce::Identifier kRomanChords{"romanChords"};
inline const juce::Identifier kShapesChord{"shapesChord"};
inline const juce::Identifier kCapoProgression{"capoProgression"};
inline const juce::Identifier kTransformChords{"transformChords"};
inline const juce::Identifier kTransformTonic{"transformTonic"};
inline const juce::Identifier kTransformScale{"transformScale"};
inline const juce::Identifier kTransformOperation{"transformOperation"};
inline const juce::Identifier kTransformSemitones{"transformSemitones"};
inline const juce::Identifier kTransformTargetTonic{"transformTargetTonic"};
inline const juce::Identifier kTransformTargetScale{"transformTargetScale"};
inline const juce::Identifier kScaleFinderNotes{"scaleFinderNotes"};
inline const juce::Identifier kScaleFinderChords{"scaleFinderChords"};
inline const juce::Identifier kScaleFinderRequireChords{"scaleFinderRequireChords"};
inline const juce::Identifier kScaleFinderRoot{"scaleFinderRoot"};
inline const juce::Identifier kScaleFinderFamily{"scaleFinderFamily"};
inline const juce::Identifier kScaleFinderMoodTag{"scaleFinderMoodTag"};
inline const juce::Identifier kScaleFinderSearch{"scaleFinderSearch"};
inline const juce::Identifier kPreviewSound{"previewSound"};
inline const juce::Identifier kSymbolStyle{"symbolStyle"};
inline const juce::Identifier kAccidentals{"accidentals"};
inline const juce::Identifier kShowSlashBass{"showSlashBass"};
inline const juce::Identifier kSpelling{"spelling"};
inline const juce::Identifier kOctaves{"octaves"};
inline const juce::Identifier kNumeralReference{"numeralReference"};
inline const juce::Identifier kInversionStyle{"inversionStyle"};
inline const juce::Identifier kSecondaryNumerals{"secondaryNumerals"};
} // namespace ids

// Bump this whenever the stored layout changes, and migrate older documents in restoreState().
inline constexpr int kCurrentStateVersion = 2;

inline constexpr int kScaleNotesStack = 100;
inline constexpr int kAnyScaleRoot = -1;

enum class TransformOperation : std::uint8_t
{
    Transpose,
    ChangeKey,
    RelabelKey,
    MapToScale
};

inline constexpr Names<TransformOperation, 4> kTransformOperations{
    {{TransformOperation::Transpose, "transpose"},
     {TransformOperation::ChangeKey, "change-key"},
     {TransformOperation::RelabelKey, "relabel-key"},
     {TransformOperation::MapToScale, "map-to-scale"}}};
inline constexpr int kMaxTransposeSemitones = theory::kSemitonesPerOctave - 1;

juce::ValueTree makeDefaultState();
std::optional<juce::ValueTree> restoreState(const juce::XmlElement& xml, const theory::Catalogue& catalogue,
                                            const guitar::TuningCatalogue& tunings);
int scaleDegreeWithin(std::size_t scaleSize, int degree);
theory::DisplayOptions displayOptionsFrom(const juce::ValueTree& preferences);
void storeDisplayOptions(juce::ValueTree preferences, const theory::DisplayOptions& options);

} // namespace guitarcomposer::plugin
