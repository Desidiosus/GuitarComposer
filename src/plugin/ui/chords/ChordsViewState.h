// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/guitar/shapes/ShapeLibrary.h"
#include "engine/session/Session.h"
#include "engine/theory/scales/Scale.h"
#include "engine/theory/time/Meter.h"
#include "plugin/chords/ScaleChordType.h"
#include "plugin/chords/ScaleRanking.h"
#include "plugin/settings/UserSettings.h"

#include <memory>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

struct ChordsViewState
{
    HandSettings hand;
    FretboardSettings fretboard;
    bool leftHanded = false;
    ChordNameSettings chordNames;
    ChordRowSettings chordRow;
    RecordingSettings recordingSettings;
    guitar::KnownShapes knownShapes;
    bool knownShapesOnly = false;
    guitar::Profile profile;
    std::shared_ptr<const session::Session> session;
    std::optional<theory::Scale> scale;
    session::SectionId currentSection{};
    std::vector<session::SectionId> selectedSections;
    ScaleChordType scaleChordType = kDefaultScaleChordType;
    ScaleRankingSource scaleRankingSource;
    bool loopSection = false;
    theory::Meter songMeter;

    bool operator==(const ChordsViewState&) const = default;
};

inline const session::Section& currentSectionIn(const ChordsViewState& state)
{
    return session::existingSection(*state.session, state.currentSection);
}

inline guitar::Profile fretboardProfile(const ChordsViewState& state)
{
    auto fretboard = state.profile;
    fretboard.highestFret = state.fretboard.frets;
    return fretboard;
}

} // namespace guitarcomposer::plugin
