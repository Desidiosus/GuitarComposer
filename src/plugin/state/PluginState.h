// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/TuningCatalogue.h"
#include "engine/session/Session.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/time/Meter.h"
#include "plugin/audio/InternalTransport.h"
#include "plugin/chords/ScaleChordType.h"
#include "plugin/state/InstrumentState.h"

#include <cstdint>
#include <juce_data_structures/juce_data_structures.h>
#include <memory>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

namespace ids
{
inline const juce::Identifier kState{"GuitarComposerState"};
inline const juce::Identifier kFormatVersion{"formatVersion"};
inline const juce::Identifier kPreviewSound{"previewSound"};
inline const juce::Identifier kCurrentSection{"currentSection"};
inline const juce::Identifier kScaleChordType{"scaleChordType"};
inline const juce::Identifier kScaleRankingSections{"scaleRankingSections"};
inline const juce::Identifier kLoopSection{"loopSection"};
inline const juce::Identifier kFollowHost{"followHost"};
inline const juce::Identifier kInternalTempo{"internalTempo"};
inline const juce::Identifier kInternalTimeSignature{"internalTimeSignature"};
} // namespace ids

// Bump this whenever the stored layout changes, and migrate older documents in restoreState().
inline constexpr std::int32_t kCurrentStateVersion = 4;

struct PluginState
{
    SongInstrument instrument;
    bool previewSound = true;
    session::Session session;
    session::SectionId currentSectionId{};
    ScaleChordType scaleChordType = kDefaultScaleChordType;
    std::vector<session::SectionId> scaleRankingSections;
    bool loopSection = false;
    bool followHost = true;
    double internalBpm = kDefaultInternalBpm;
    theory::TimeSignature internalSignature{};
};

PluginState newProjectState();
std::unique_ptr<juce::XmlElement> stateXml(const PluginState& state);
std::optional<PluginState> restoreState(const juce::XmlElement& xml, const guitar::TuningCatalogue& tunings,
                                        const theory::Catalogue& catalogue);

} // namespace guitarcomposer::plugin
