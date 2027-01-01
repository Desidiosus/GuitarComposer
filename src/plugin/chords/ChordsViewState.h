// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/guitar/shapes/ShapeLibrary.h"
#include "engine/progression/ChordSlot.h"
#include "engine/session/Session.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/scales/Scale.h"
#include "engine/theory/time/Meter.h"
#include "plugin/chords/ScaleChordType.h"
#include "plugin/chords/ScaleRanking.h"
#include "plugin/guitar/FretboardNotes.h"
#include "plugin/settings/UserSettings.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

class ProjectStore;

struct ChordsViewSelection
{
    std::vector<session::SectionId> sections;
    /// Empty when several slots are selected.
    std::optional<std::size_t> slotIndex;

    bool operator==(const ChordsViewSelection&) const = default;
};

struct ChordsViewState
{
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
    ChordsViewSelection selection;
    ScaleChordType scaleChordType = kDefaultScaleChordType;
    ScaleRankingSource scaleRankingSource;
    bool loopSection = false;
    theory::Meter songMeter;

    bool operator==(const ChordsViewState&) const = default;
};

ChordsViewState readChordsViewState(const UserSettings& userSettings, const ProjectStore& store,
                                    const theory::Meter& songMeter, const ChordsViewSelection& selection,
                                    const std::optional<ChordsViewState>& previous, const theory::Catalogue& catalogue);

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

const progression::ChordSlot* selectedSlotIn(const ChordsViewState& state);
/// Without notes when a rest is selected.
std::optional<FretboardChord> selectedFretboardChordIn(const ChordsViewState& state);

} // namespace guitarcomposer::plugin
