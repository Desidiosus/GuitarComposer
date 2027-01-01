// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordsViewState.h"

#include "engine/session/SongScale.h"
#include "plugin/chords/SectionSelection.h"
#include "plugin/state/InstrumentState.h"
#include "plugin/state/ProjectStore.h"

namespace guitarcomposer::plugin
{

namespace
{

bool detectsSameScale(const session::Session& session, const session::Session& other)
{
    return session.scale == other.scale && session::chordsIn(session, {}) == session::chordsIn(other, {});
}

// Resizing a chord sends a change per mouse move, so detection runs only when the chords change.
std::optional<theory::Scale> songScaleOf(const session::Session& session,
                                         const std::optional<ChordsViewState>& previous,
                                         const theory::Catalogue& catalogue)
{
    if (previous && detectsSameScale(*previous->session, session))
    {
        return previous->scale;
    }
    return session::songScale(session, catalogue);
}

} // namespace

ChordsViewState readChordsViewState(const UserSettings& userSettings, const ProjectStore& store,
                                    const theory::Meter& songMeter, const ChordsViewSelection& selection,
                                    const std::optional<ChordsViewState>& previous, const theory::Catalogue& catalogue)
{
    auto state = store.read(
        [&](const ProjectState& project)
        {
            const auto& settings = project.settings;
            return ChordsViewState{.fretboard = userSettings.fretboard,
                                   .leftHanded = userSettings.leftHanded,
                                   .chordNames = userSettings.chordNames,
                                   .chordRow = userSettings.chordRow,
                                   .recordingSettings = userSettings.recording,
                                   .knownShapes = userSettings.knownShapes,
                                   .knownShapesOnly = userSettings.knownShapesOnly,
                                   .profile = profileFrom(settings.instrument, userSettings.hand),
                                   .session = project.history.shared(),
                                   .scale = {},
                                   .currentSection = project.currentSectionId,
                                   .selection = selection,
                                   .scaleChordType = settings.scaleChordType,
                                   .scaleRankingSource = {.sections = settings.scaleRankingSections,
                                                          .recordedChords = project.scaleRankingRecordedChords},
                                   .loopSection = settings.playbackSettings.loopSection,
                                   .songMeter = songMeter};
        });
    state.scale = songScaleOf(*state.session, previous, catalogue);
    state.selection.sections = stillSelected(selection.sections, *state.session, state.currentSection);
    return state;
}

const progression::ChordSlot* selectedSlotIn(const ChordsViewState& state)
{
    const auto& slots = currentSectionIn(state).slots;
    const auto index = state.selection.slotIndex;
    return index && *index < slots.size() ? &slots[*index] : nullptr;
}

std::optional<FretboardChord> selectedFretboardChordIn(const ChordsViewState& state)
{
    const auto* slot = selectedSlotIn(state);
    if (slot == nullptr)
    {
        return std::nullopt;
    }
    return slot->chord ? fretboardChordOf(*slot->chord, fretboardProfile(state)) : FretboardChord{};
}

} // namespace guitarcomposer::plugin
