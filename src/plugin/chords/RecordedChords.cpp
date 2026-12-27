// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/RecordedChords.h"

#include "engine/analysis/ChordGrouping.h"
#include "engine/math/FloatCompare.h"
#include "engine/theory/pitch/PitchClassSet.h"

#include <algorithm>
#include <ranges>

namespace guitarcomposer::plugin
{
namespace
{

// A player can play the first note of a bar slightly early.
constexpr double kMaxEarlyStartBeats = 0.2;

} // namespace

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

std::vector<RecordedChord> recordedChords(const std::span<const analysis::NoteEvent> notes,
                                          const theory::Meter& songMeter, const std::optional<theory::Scale>& scale,
                                          const theory::Catalogue& catalogue, const theory::DisplayOptions& options)
{
    auto delayedNotes = notes | std::ranges::to<std::vector>();
    for (auto& note : delayedNotes)
    {
        note.startBeats += kMaxEarlyStartBeats;
    }
    std::vector<RecordedChord> chords;
    for (const auto& detected : analysis::detectChords(delayedNotes, songMeter, catalogue, options).chords)
    {
        const progression::Chord chord{.midiNotes = detected.notes, .name = detected.name.chord};
        chords.push_back(
            {.startBeats = detected.startBeats - kMaxEarlyStartBeats,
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
