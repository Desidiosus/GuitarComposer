// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/RecordedChords.h"

#include "engine/analysis/ChordGrouping.h"
#include "engine/math/FloatCompare.h"
#include "engine/theory/pitch/PitchClassSet.h"

#include <algorithm>
#include <ranges>

namespace guitarcomposer::plugin
{

bool isSingleNote(const RecordedChord& chord)
{
    return theory::PitchClassSet::of(chord.chord.midiNotes).size() == 1;
}

progression::Chord chordToPlay(const RecordedChord& recordedChord, const bool playAsGuitarChords,
                               const theory::Catalogue& catalogue, const guitar::VoicingSetup& setup)
{
    if (!playAsGuitarChords || isSingleNote(recordedChord))
    {
        return recordedChord.chord;
    }
    return chordForSection(recordedChord, playAsGuitarChords, catalogue, setup);
}

progression::Chord chordForSection(const RecordedChord& recordedChord, const bool playAsGuitarChords,
                                   const theory::Catalogue& catalogue, const guitar::VoicingSetup& setup)
{
    const auto& chord = recordedChord.chord;
    return playAsGuitarChords ? progression::guitarChordFromPlayed(*chord.name, chord.midiNotes, catalogue, setup)
                              : progression::chordFromPlayed(*chord.name, chord.midiNotes, catalogue, setup);
}

std::vector<RecordedChord> recordedChords(const session::Recording& recording,
                                          const std::optional<theory::Scale>& scale, const theory::Catalogue& catalogue,
                                          const theory::DisplayOptions& options)
{
    std::vector<RecordedChord> chords;
    for (const auto& detected :
         analysis::detectChords(recording.notes, recording.meter, analysis::DetectionMode::Complex, catalogue, options)
             .chords)
    {
        const progression::Chord chord{.midiNotes = detected.notes, .name = detected.name.chord};
        chords.push_back(
            {.startBeats = detected.startBeats,
             .chord = chord,
             .text = slotText({.chord = chord, .lengthBeats = detected.lengthBeats}, scale, catalogue, options)});
    }
    return chords;
}

bool areSameChords(const std::span<const RecordedChord> before, const std::span<const RecordedChord> after,
                   const std::span<const std::size_t> indices)
{
    return std::ranges::all_of(indices, [&](const std::size_t index)
                               { return math::almostEqual(before[index].startBeats, after[index].startBeats); });
}

} // namespace guitarcomposer::plugin
