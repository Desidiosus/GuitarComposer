// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/shapes/ShapeGenerator.h"
#include "engine/session/Section.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/time/Meter.h"
#include "plugin/midi/MidiFileImport.h"

#include <cstddef>
#include <juce_core/juce_core.h>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

struct ImportedSlots
{
    std::vector<progression::ChordSlot> slots;
    std::size_t leftOut = 0;
    theory::Meter meter;
};

/// Chords past \p maxSlots are counted in ImportedSlots::leftOut.
ImportedSlots importedSlots(const MidiFileContents& contents, TrackChoice track, double gridStepBeats,
                            std::size_t maxSlots, const theory::Catalogue& catalogue,
                            const theory::DisplayOptions& options, const guitar::VoicingSetup& setup);
std::string sectionNameFor(const juce::File& file);
std::optional<theory::Meter> sectionMeterFor(const theory::Meter& fileMeter, const theory::Meter& songMeter);
juce::String leftOutMessage(std::size_t leftOut);

} // namespace guitarcomposer::plugin
