// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/analysis/MelodyFilter.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <ranges>
#include <utility>

namespace guitarcomposer::analysis
{
namespace
{

// A player can release a chord after the next one starts.
constexpr double kMaxLateReleaseBeats = 0.2;

// A player can release some notes of a chord early.
constexpr std::size_t kMinSoundingChordNoteCount = 2;

constexpr double kMaxMelodyNoteLengthRatio = 2.0 / 3.0;

std::vector<SoundingNote> notesBelow(const std::span<const SoundingNote> notes, const std::int32_t noteNumber)
{
    return notes | std::views::filter([noteNumber](const SoundingNote& note) { return note.note < noteNumber; }) |
           std::ranges::to<std::vector>();
}

bool isStillSounding(const SoundingNote& chordNote, const SoundingNote& laterNote)
{
    return roundedBeats(chordNote.end - laterNote.start) > kMaxLateReleaseBeats || ringTogether(chordNote, laterNote);
}

std::vector<SoundingNote> stillSoundingChord(const std::vector<SoundingNote>& chordNotes, const SoundingNote& laterNote)
{
    const auto soundingChordNotes = chordNotes |
                                    std::views::filter([&laterNote](const SoundingNote& chordNote)
                                                       { return isStillSounding(chordNote, laterNote); }) |
                                    std::ranges::to<std::vector>();
    if (noteNumbersOf(soundingChordNotes).size() < kMinSoundingChordNoteCount)
    {
        return {};
    }
    return isStrum(soundingChordNotes) ? soundingChordNotes : chordNotes;
}

std::pair<std::int32_t, double> noteNumberAndLength(const SoundingNote& note)
{
    return {note.note, note.length()};
}

bool isAboveAll(const SoundingNote& note, const std::span<const SoundingNote> chordNotes)
{
    return std::ranges::all_of(chordNotes,
                               [&note](const SoundingNote& chordNote) { return chordNote.note < note.note; });
}

bool isShortNoteOverChord(const std::span<const SoundingNote> chordNotes, const SoundingNote& note)
{
    return isStrum(chordNotes) && isAboveAll(note, chordNotes) &&
           std::ranges::all_of(chordNotes, [&note](const SoundingNote& chordNote)
                               { return note.length() < kMaxMelodyNoteLengthRatio * chordNote.length(); });
}

// The third of a chord is often its top note, as in an open D.
bool isMelodyStruckWithChord(const std::span<const SoundingNote> notesBelowHighest, const SoundingNote& highest)
{
    return isShortNoteOverChord(notesBelowHighest, highest) &&
           pitchClassesOf(notesBelowHighest).size() >= kTriadPitchClassCount;
}

bool isMelodyOverHeldChord(const std::span<const SoundingNote> chordNotes,
                           const std::span<const SoundingNote> notesBelowHighest, const SoundingNote& highest)
{
    return isShortNoteOverChord(chordNotes, highest) &&
           std::ranges::none_of(notesBelowHighest,
                                [chordNotes](const SoundingNote& note) { return isAboveAll(note, chordNotes); });
}

} // namespace

std::vector<SoundingNote> withoutMelody(const std::span<const SoundingNote> notes)
{
    std::vector<SoundingNote> remaining;
    std::vector<SoundingNote> chordNotes;
    for (const auto struckNotes : notesByOnset(notes))
    {
        const auto& highest = std::ranges::max(struckNotes, {}, &noteNumberAndLength);
        const auto notesBelowHighest = notesBelow(struckNotes, highest.note);
        chordNotes = stillSoundingChord(chordNotes, highest);
        const bool chordIsStruck = isStrum(struckNotes);
        const bool highestIsMelody = chordIsStruck ? isMelodyStruckWithChord(notesBelowHighest, highest)
                                                   : isMelodyOverHeldChord(chordNotes, notesBelowHighest, highest);
        if (chordIsStruck)
        {
            chordNotes = isShortNoteOverChord(notesBelowHighest, highest)
                             ? notesBelowHighest
                             : struckNotes | std::ranges::to<std::vector>();
        }
        std::ranges::copy(highestIsMelody ? std::span<const SoundingNote>(notesBelowHighest) : struckNotes,
                          std::back_inserter(remaining));
    }
    return remaining;
}

} // namespace guitarcomposer::analysis
