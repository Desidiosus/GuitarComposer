// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/LabSettings.h"

#include "engine/guitar/instrument/Profile.h"
#include "engine/theory/harmony/Diatonic.h"

#include <algorithm>
#include <cstdint>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kDefaultScaleDegree = 5;
constexpr auto kDefaultScaleId = "major";
constexpr auto kDefaultTargetScaleId = "aeolian";
constexpr std::int32_t kDefaultTransposeSemitones = 2;

} // namespace

juce::ValueTree makeDefaultLabSettings()
{
    juce::ValueTree lab(ids::kLabSettings);
    lab.setProperty(ids::kShapeMaxSpan, guitar::Profile{}.maxSpan, nullptr);
    lab.setProperty(ids::kShapeMaxFingers, guitar::Profile{}.maxFingers, nullptr);
    lab.setProperty(ids::kNotesInput, "C3 E3 G3", nullptr);
    lab.setProperty(ids::kChordInput, "Cmaj7", nullptr);
    lab.setProperty(ids::kNameNotesSelection, "", nullptr);
    lab.setProperty(ids::kScaleTonic, 0, nullptr);
    lab.setProperty(ids::kScaleId, kDefaultScaleId, nullptr);
    lab.setProperty(ids::kScaleStack, static_cast<std::int32_t>(theory::Stack::Sevenths) + 1, nullptr);
    lab.setProperty(ids::kScaleDegree, kDefaultScaleDegree, nullptr);
    lab.setProperty(ids::kRomanTonic, 0, nullptr);
    lab.setProperty(ids::kRomanScale, kDefaultScaleId, nullptr);
    lab.setProperty(ids::kRomanNumerals, "I vi IV V7", nullptr);
    lab.setProperty(ids::kRomanChords, "C Am F G7 Bb Fm/Ab", nullptr);
    lab.setProperty(ids::kShapesChord, "C", nullptr);
    lab.setProperty(ids::kCapoProgression, "E A B C#m", nullptr);
    lab.setProperty(ids::kTransformChords, "C Am F G7", nullptr);
    lab.setProperty(ids::kTransformTonic, 0, nullptr);
    lab.setProperty(ids::kTransformScale, kDefaultScaleId, nullptr);
    writeChoice(lab, ids::kTransformOperation, kTransformOperations, TransformOperation::Transpose);
    lab.setProperty(ids::kTransformSemitones, kDefaultTransposeSemitones, nullptr);
    lab.setProperty(ids::kTransformTargetTonic, 0, nullptr);
    lab.setProperty(ids::kTransformTargetScale, kDefaultTargetScaleId, nullptr);
    lab.setProperty(ids::kScaleFinderNotes, "C E G", nullptr);
    lab.setProperty(ids::kScaleFinderChords, "Dm7 G7", nullptr);
    lab.setProperty(ids::kScaleFinderRequireChords, false, nullptr);
    lab.setProperty(ids::kScaleFinderRoot, kAnyScaleRoot, nullptr);
    lab.setProperty(ids::kScaleFinderFamily, "", nullptr);
    lab.setProperty(ids::kScaleFinderMoodTag, "", nullptr);
    lab.setProperty(ids::kScaleFinderSearch, "", nullptr);
    return lab;
}

std::int32_t scaleDegreeWithin(const std::size_t scaleSize, const std::int32_t degree)
{
    const std::int32_t degrees = static_cast<std::int32_t>(scaleSize);
    return degree >= 1 && degree <= degrees ? degree : std::min(kDefaultScaleDegree, degrees);
}

} // namespace guitarcomposer::plugin
