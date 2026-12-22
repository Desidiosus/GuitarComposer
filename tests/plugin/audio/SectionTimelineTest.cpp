// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/SectionTimeline.h"

#include "MidiPitches.h"
#include "SessionTestData.h"
#include "plugin/midi/MidiClip.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace testdata;

namespace
{

const std::vector<std::int32_t> kCMajor{kC4, kE4, kG4};
const std::vector<std::int32_t> kEMajor{kB3, kE4, kGSharp4};

SectionTimeline cThenE()
{
    return {.chords = {{.startBeats = 0.0, .endBeats = 4.0, .notes = noteSetOf(kCMajor)},
                       {.startBeats = 4.0, .endBeats = 8.0, .notes = noteSetOf(kEMajor)}},
            .lengthBeats = 8.0};
}

std::vector<NoteEdge> edgesOf(const std::vector<std::int32_t>& notes, const double beat, const bool on)
{
    std::vector<NoteEdge> edges;
    for (const std::int32_t note : notes)
    {
        edges.push_back({.beat = beat, .note = note, .on = on});
    }
    return edges;
}

std::vector<NoteEdge> edgesIn(const SectionTimeline& timeline, const double from, const double to)
{
    std::vector<NoteEdge> edges;
    forEachEdge(timeline, from, to, [&edges](const NoteEdge& edge) { edges.push_back(edge); });
    return edges;
}

std::vector<NoteEdge> joined(std::vector<NoteEdge> first, const std::vector<NoteEdge>& second)
{
    first.insert(first.end(), second.begin(), second.end());
    return first;
}

} // namespace

TEST_CASE("timeline chords follow the unrolled section and skip rests", "[timeline]")
{
    const session::Section section{.slots = {slot("C", 4.0), noChord(4.0), slot("G", 8.0)}};

    const auto timeline = sectionTimeline(section, kCommonTime);

    CHECK(timeline == SectionTimeline{.chords = {{.startBeats = 0.0,
                                                  .endBeats = 4.0,
                                                  .notes = noteSetOf(playableNotes(sessionChord("C").midiNotes))},
                                                 {.startBeats = 8.0,
                                                  .endBeats = 16.0,
                                                  .notes = noteSetOf(playableNotes(sessionChord("G").midiNotes))}},
                                      .lengthBeats = 16.0});
}

TEST_CASE("notes spanning a beat leave out the chord starting on it", "[timeline]")
{
    const auto timeline = cThenE();

    CHECK(notesSpanning(timeline, 0.0).none());
    CHECK(notesSpanning(timeline, 2.0) == noteSetOf(kCMajor));
    CHECK(notesSpanning(timeline, 4.0).none());
}

TEST_CASE("a beat range ending at a chord start leaves its note-ons out", "[timeline]")
{
    CHECK(edgesIn(cThenE(), 0.0, 4.0) == joined(edgesOf(kCMajor, 0.0, true), edgesOf(kCMajor, 4.0, false)));
}
