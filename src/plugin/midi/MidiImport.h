// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "engine/guitar/shapes/ShapeGenerator.h"
#include "engine/sketch/Section.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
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
    std::vector<sketch::ChordSlot> slots;
    std::size_t leftOut = 0;
    analysis::Meter meter;
};

/// Chords past \p room are counted in ImportedSlots::leftOut and never voiced.
ImportedSlots importedSlots(const MidiFileContents& contents, TrackChoice track, double gridStepBeats, std::size_t room,
                            const theory::Catalogue& catalogue, const theory::DisplayOptions& options,
                            const guitar::Setup& setup);
std::string sectionNameFor(const juce::File& file);
std::optional<analysis::Meter> sectionMeterFor(const analysis::Meter& fileMeter, const analysis::Meter& songMeter);
juce::String leftOutMessage(std::size_t leftOut);

} // namespace guitarcomposer::plugin
