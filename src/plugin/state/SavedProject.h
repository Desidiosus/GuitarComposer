// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/TuningCatalogue.h"
#include "engine/session/Recording.h"
#include "engine/session/Session.h"
#include "engine/theory/Catalogue.h"
#include "plugin/audio/PlaybackSettings.h"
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

// Bump this whenever the stored layout changes, and migrate older documents in restoreProject().
inline constexpr std::int32_t kCurrentFormatVersion = 4;

struct SavedProject
{
    SongInstrument instrument;
    PlaybackSettings playbackSettings;
    session::Session session;
    session::Recording recording;
    session::SectionId currentSectionId{};
    ScaleChordType scaleChordType = kDefaultScaleChordType;
    std::vector<session::SectionId> scaleRankingSections;
};

SavedProject newProject();
std::unique_ptr<juce::XmlElement> projectXml(const SavedProject& project);
std::optional<SavedProject> restoreProject(const juce::XmlElement& xml, const guitar::TuningCatalogue& tunings,
                                           const theory::Catalogue& catalogue);

} // namespace guitarcomposer::plugin
