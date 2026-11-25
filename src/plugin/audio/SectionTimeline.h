// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "engine/math/FloatCompare.h"
#include "engine/sketch/Section.h"
#include "engine/theory/Constants.h"

#include <algorithm>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <span>
#include <vector>

namespace guitarcomposer::plugin
{

using NoteSet = std::bitset<theory::kMidiNoteCount>;

struct PlayedChord
{
    double startBeats = 0.0;
    double endBeats = 0.0;
    NoteSet notes{};

    bool operator==(const PlayedChord& other) const
    {
        return math::almostEqual(startBeats, other.startBeats) && math::almostEqual(endBeats, other.endBeats) &&
               notes == other.notes;
    }
};

struct SectionTimeline
{
    std::vector<PlayedChord> chords{};
    double lengthBeats = 0.0;

    bool operator==(const SectionTimeline& other) const
    {
        return chords == other.chords && math::almostEqual(lengthBeats, other.lengthBeats);
    }
};

NoteSet noteSetOf(std::span<const std::int32_t> midiNotes);
SectionTimeline sectionTimeline(const sketch::Section& section, const analysis::Meter& songMeter);

/// Leaves out the chord that starts at \p beat.
NoteSet notesSpanning(const SectionTimeline& timeline, double beat);
/// Like notesSpanning(), plus the chord starting at \p beat.
NoteSet notesAt(const SectionTimeline& timeline, double beat);

struct NoteEdge
{
    double beat = 0.0;
    std::int32_t note = 0;
    bool on = false;

    bool operator==(const NoteEdge&) const = default;
};

template <typename Visit> void forEachNote(const NoteSet& notes, Visit&& visit)
{
    for (std::size_t note = 0; note < notes.size(); ++note)
    {
        if (notes.test(note))
        {
            visit(static_cast<std::int32_t>(note));
        }
    }
}

/// Note-offs at ends in (\p from, \p to], note-ons at starts in [\p from, \p to), in beat order with offs first.
template <typename Visit> void forEachEdge(const SectionTimeline& timeline, double from, double to, Visit&& visit)
{
    const auto visitEdges = [&visit](const NoteSet& notes, const double beat, const bool on)
    { forEachNote(notes, [&](const std::int32_t note) { visit(NoteEdge{.beat = beat, .note = note, .on = on}); }); };

    // Chords never overlap. That keeps their ends sorted and each chord's offs before the next chord's ons.
    const auto firstEndingAfter = std::ranges::upper_bound(timeline.chords, from, {}, &PlayedChord::endBeats);
    for (const auto& chord : std::ranges::subrange(firstEndingAfter, timeline.chords.end()))
    {
        if (chord.startBeats >= to)
        {
            break;
        }
        if (chord.startBeats >= from)
        {
            visitEdges(chord.notes, chord.startBeats, true);
        }
        if (chord.endBeats <= to)
        {
            visitEdges(chord.notes, chord.endBeats, false);
        }
    }
}

} // namespace guitarcomposer::plugin
