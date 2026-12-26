// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/RecordedChords.h"

#include "engine/analysis/ChordGrouping.h"
#include "engine/math/FloatCompare.h"
#include "engine/theory/pitch/PitchClassSet.h"

#include <algorithm>
#include <limits>
#include <ranges>

namespace guitarcomposer::plugin
{
namespace
{

// Chord starts are rounded, so cutting a note there can leave a tiny piece.
constexpr double kMinRemainingBeats = 1e-6;
// A player can play the first note of a bar slightly early.
constexpr double kMaxEarlyStartBeats = 0.2;

std::vector<analysis::NoteEvent> withoutBeatRange(const std::span<const analysis::NoteEvent> notes,
                                                  const double startBeats, const double endBeats)
{
    std::vector<analysis::NoteEvent> remaining;
    const auto keepPart = [&remaining](analysis::NoteEvent note, const double partStart, const double partEnd)
    {
        if (partEnd - partStart > kMinRemainingBeats)
        {
            note.startBeats = partStart;
            note.durationBeats = partEnd - partStart;
            remaining.push_back(note);
        }
    };
    for (const auto& note : notes)
    {
        const double noteEnd = analysis::endBeats(note);
        if (noteEnd < startBeats || note.startBeats >= endBeats)
        {
            remaining.push_back(note);
            continue;
        }
        keepPart(note, note.startBeats, startBeats);
        keepPart(note, endBeats, noteEnd);
    }
    return remaining;
}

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

std::vector<analysis::NoteEvent> withoutChords(const std::span<const analysis::NoteEvent> notes,
                                               const std::span<const RecordedChord> chords,
                                               const std::span<const std::size_t> indices)
{
    auto remaining = notes | std::ranges::to<std::vector>();
    for (const std::size_t index : indices)
    {
        const double endBeats =
            index + 1 < chords.size() ? chords[index + 1].startBeats : std::numeric_limits<double>::infinity();
        remaining = withoutBeatRange(remaining, chords[index].startBeats, endBeats);
    }
    return remaining;
}

} // namespace guitarcomposer::plugin
