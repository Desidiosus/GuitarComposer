// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/SectionClip.h"

#include "SessionTestData.h"
#include "engine/math/FloatCompare.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <ranges>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace testdata;

namespace
{

using ChordNotes = std::vector<std::vector<std::int32_t>>;

const theory::Meter kThreeFour{.changes = {{.startBeats = 0.0, .numerator = 3, .denominator = 4}}};
const theory::Meter kSixEight{.changes = {{.startBeats = 0.0, .numerator = 6, .denominator = 8}}};

std::vector<double> timingBeats(const MidiClip& clip, double ChordTiming::* field)
{
    return std::ranges::to<std::vector>(timedChords(clip) | std::views::transform(&TimedChord::timing) |
                                        std::views::transform(field));
}

std::vector<double> startsOf(const MidiClip& clip)
{
    return timingBeats(clip, &ChordTiming::startBeats);
}

std::vector<double> lengthsOf(const MidiClip& clip)
{
    return timingBeats(clip, &ChordTiming::lengthBeats);
}

bool sameBeats(const std::vector<double>& beats, const std::vector<double>& expected)
{
    return std::ranges::equal(beats, expected, [](const double a, const double b) { return math::almostEqual(a, b); });
}

std::vector<std::int32_t> notesOf(const std::string_view symbol)
{
    return chordNamed(symbol).midiNotes;
}

} // namespace

TEST_CASE("a section clip plays each chord at its start and length", "[sectionclip]")
{
    const session::Section section{.slots = {slot("C", 4.0), slot("G", 2.0)}};

    const auto clip = sectionClip(section, kCommonTime);

    CHECK(clip.chords == ChordNotes{notesOf("C"), notesOf("G")});
    CHECK(sameBeats(startsOf(clip), {0.0, 4.0}));
    CHECK(sameBeats(lengthsOf(clip), {4.0, 2.0}));
}

TEST_CASE("rests in a section clip are silence that keeps its time", "[sectionclip]")
{
    const session::Section section{.slots = {slot("C", 4.0), noChord(4.0), slot("G", 4.0)}};

    const auto clip = sectionClip(section, kCommonTime);

    CHECK(clip.chords == ChordNotes{notesOf("C"), notesOf("G")});
    CHECK(sameBeats(startsOf(clip), {0.0, 8.0}));
}

TEST_CASE("a section clip keeps a trailing rest in its length", "[sectionclip]")
{
    const session::Section section{.slots = {slot("C", 4.0), noChord(4.0)}};

    CHECK(math::almostEqual(sectionClip(section, kCommonTime).lengthBeats, 8.0));
}

TEST_CASE("a section clip plays repeats out in full", "[sectionclip]")
{
    const session::Section section{.slots = {slot("C", 4.0), slot("G", 4.0)},
                                   .repeat = progression::Repeat{.startSlot = 0, .bodySlotCount = 2, .passCount = 3}};

    const auto clip = sectionClip(section, kCommonTime);

    CHECK(clip.chords ==
          ChordNotes{notesOf("C"), notesOf("G"), notesOf("C"), notesOf("G"), notesOf("C"), notesOf("G")});
    CHECK(sameBeats(startsOf(clip), {0.0, 4.0, 8.0, 12.0, 16.0, 20.0}));
    CHECK(math::almostEqual(clip.lengthBeats, 24.0));
}

TEST_CASE("a section clip takes the section meter over the song meter", "[sectionclip]")
{
    const session::Section section{.meter = kSixEight, .slots = {slot("C", 3.0)}};

    CHECK(sectionClip(section, kCommonTime).meter == kSixEight);
}

TEST_CASE("a section clip follows the song meter without its own", "[sectionclip]")
{
    const session::Section section{.slots = {slot("C", 3.0)}};

    CHECK(sectionClip(section, kThreeFour).meter == kThreeFour);
}

TEST_CASE("a section clip is named after its section", "[sectionclip]")
{
    const session::Section section{.name = "Verse 2", .slots = {slot("C", 4.0)}};

    CHECK(sectionClip(section, kCommonTime).name == "Verse 2");
}
