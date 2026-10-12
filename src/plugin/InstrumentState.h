// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Profile.h"
#include "engine/guitar/ShapeGenerator.h"
#include "engine/guitar/ShapeLibrary.h"
#include "engine/guitar/TuningCatalogue.h"

#include <juce_data_structures/juce_data_structures.h>

namespace guitarcomposer::plugin
{

namespace ids
{
inline const juce::Identifier kInstrument{"Instrument"};
inline const juce::Identifier kTuningId{"tuningId"};
inline const juce::Identifier kCustomTuning{"customTuning"};
inline const juce::Identifier kCapo{"capo"};
inline const juce::Identifier kHighestFret{"highestFret"};
inline const juce::Identifier kMaxSpan{"maxSpan"};
inline const juce::Identifier kMaxFingers{"maxFingers"};
inline const juce::Identifier kLeftHanded{"leftHanded"};
inline const juce::Identifier kShapeStyle{"shapeStyle"};
inline const juce::Identifier kRegionEnabled{"regionEnabled"};
inline const juce::Identifier kRegionLow{"regionLow"};
inline const juce::Identifier kRegionHigh{"regionHigh"};
inline const juce::Identifier kMaxDifficulty{"maxDifficulty"};
inline const juce::Identifier kPartialShapes{"partialShapes"};
inline const juce::Identifier kKnownShapes{"KnownShapes"};
inline const juce::Identifier kKnownShape{"Shape"};
inline const juce::Identifier kShapeKey{"key"};
} // namespace ids

struct GuitarSetup
{
    guitar::Profile profile;
    guitar::KnownShapes known;
    const guitar::ShapeLibrary* library = nullptr;

    [[nodiscard]] guitar::ShapeSources sources(const theory::Catalogue& catalogue,
                                               const std::size_t limit) const
    {
        return {.catalogue = &catalogue, .library = library, .known = &known, .weights = {}, .limit = limit};
    }
};

juce::ValueTree makeDefaultInstrument();
void validateInstrument(juce::ValueTree& instrument, const guitar::TuningCatalogue* tunings);
void validateKnownShapes(juce::ValueTree& knownShapes);

guitar::Profile profileFrom(const juce::ValueTree& instrument, const guitar::TuningCatalogue* tunings);
void storeProfile(juce::ValueTree& instrument, const guitar::Profile& profile);

guitar::KnownShapes knownShapesFrom(const juce::ValueTree& knownShapes);
void setShapeKnown(juce::ValueTree& knownShapes, const guitar::ShapeKey& key, bool known);

} // namespace guitarcomposer::plugin
