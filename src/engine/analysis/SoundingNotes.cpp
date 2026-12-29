// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/analysis/SoundingNotes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <ranges>

namespace guitarcomposer::analysis
{
namespace
{

constexpr double kTimeGridPerBeat = 1e6;

// Slightly over half, so notes that each overlap half of the next stay single notes.
constexpr double kMinRingingOverlapFraction = 0.51;

// Two notes struck together are often part of a fingerpicked arpeggio.
constexpr std::size_t kMinStrummedNoteCount = 3;

bool startTogether(const SoundingNote& first, const SoundingNote& second)
{
    return second.start - first.start <= kMaxStrumGapBeats;
}

bool startAtSameTime(const SoundingNote& first, const SoundingNote& second)
{
    return first.start == second.start;
}

bool allSoundAt(const std::span<const SoundingNote> notes, const double time)
{
    return std::ranges::all_of(notes, [time](const SoundingNote& note) { return note.end > time; });
}

} // namespace

double roundedBeats(const double beats)
{
    return std::round(beats * kTimeGridPerBeat) / kTimeGridPerBeat;
}

theory::PitchClassSet pitchClassesOf(const std::span<const SoundingNote> notes)
{
    return theory::PitchClassSet::of(notes | std::views::transform(&SoundingNote::note));
}

// Two tracks can play the same notes.
std::set<std::int32_t> noteNumbersOf(const std::span<const SoundingNote> notes)
{
    return notes | std::views::transform(&SoundingNote::note) | std::ranges::to<std::set>();
}

bool ringTogether(const SoundingNote& first, const SoundingNote& second)
{
    const double overlap = std::min(first.end, second.end) - std::max(first.start, second.start);
    return overlap > kMinRingingOverlapFraction * std::min(first.length(), second.length());
}

bool isStrum(const std::span<const SoundingNote> struckNotes)
{
    return noteNumbersOf(struckNotes).size() >= kMinStrummedNoteCount;
}

bool isSingleNote(const std::span<const SoundingNote> struckNotes)
{
    return noteNumbersOf(struckNotes).size() == 1;
}

std::vector<std::span<const SoundingNote>> notesPlayedTogether(const std::span<const SoundingNote> notes)
{
    return notes | std::views::chunk_by(&startTogether) | std::ranges::to<std::vector<std::span<const SoundingNote>>>();
}

std::vector<std::span<const SoundingNote>> notesByOnset(const std::span<const SoundingNote> notes)
{
    std::vector<std::span<const SoundingNote>> onsets;
    for (const auto struckNotes : notesPlayedTogether(notes))
    {
        if (allSoundAt(struckNotes, struckNotes.back().start))
        {
            onsets.emplace_back(struckNotes);
        }
        else
        {
            std::ranges::copy(struckNotes | std::views::chunk_by(&startAtSameTime), std::back_inserter(onsets));
        }
    }
    return onsets;
}

} // namespace guitarcomposer::analysis
