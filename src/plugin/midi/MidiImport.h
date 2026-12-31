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

inline constexpr auto kSectionFullMessage = "The section is full, so nothing was added.";

std::vector<progression::ChordSlot> importedSlots(const MidiFileContents& contents, TrackChoice track,
                                                  double gridStepBeats, const theory::Catalogue& catalogue,
                                                  const theory::DisplayOptions& options,
                                                  const guitar::VoicingSetup& setup);
std::string sectionNameFor(const juce::File& file);
std::optional<theory::Meter> sectionMeterFor(const theory::Meter& fileMeter, const theory::Meter& songMeter);
juce::String leftOutMessage(std::size_t leftOutCount);
juce::String leftOutChordsMessage(std::size_t leftOutChordCount);

} // namespace guitarcomposer::plugin
