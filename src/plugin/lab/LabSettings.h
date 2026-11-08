// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Constants.h"
#include "plugin/state/StateValues.h"

#include <cstddef>
#include <cstdint>
#include <juce_data_structures/juce_data_structures.h>

namespace guitarcomposer::plugin
{

namespace ids
{
inline const juce::Identifier kLabSettings{"LabSettings"};
inline const juce::Identifier kShapeMaxSpan{"shapeMaxSpan"};
inline const juce::Identifier kShapeMaxFingers{"shapeMaxFingers"};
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
} // namespace ids

inline constexpr std::int32_t kScaleNotesStack = 100;
inline constexpr std::int32_t kAnyScaleRoot = -1;

enum class TransformOperation : std::uint8_t
{
    Transpose,
    ChangeKey,
    RelabelKey,
    MapToScale
};

inline constexpr Names<TransformOperation, 4> kTransformOperations{{{TransformOperation::Transpose, "transpose"},
                                                                    {TransformOperation::ChangeKey, "change-key"},
                                                                    {TransformOperation::RelabelKey, "relabel-key"},
                                                                    {TransformOperation::MapToScale, "map-to-scale"}}};
inline constexpr std::int32_t kMaxTransposeSemitones = theory::kSemitonesPerOctave - 1;

juce::ValueTree makeDefaultLabSettings();
std::int32_t scaleDegreeWithin(std::size_t scaleSize, std::int32_t degree);

} // namespace guitarcomposer::plugin
