// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/MidiImport.h"

#include "SessionTestData.h"
#include "engine/math/FloatCompare.h"
#include "engine/progression/Slots.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <initializer_list>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using testdata::shippedCatalogue;

namespace
{

constexpr double kQuarterGrid = 1.0;

void addBlock(MidiTrack& track, const double start, const double length,
              const std::initializer_list<std::int32_t> notes)
{
    for (const std::int32_t note : notes)
    {
        track.events.push_back({.startBeats = start, .durationBeats = length, .note = note});
    }
}

std::vector<progression::ChordSlot> slotsOf(const MidiFileContents& contents, const TrackChoice track = 0)
{
    return importedSlots(contents, track, kQuarterGrid, progression::maxLengthInBeats({}, testdata::kCommonTime),
                         shippedCatalogue(), {}, guitar::VoicingSetup{})
        .slots;
}

MidiTrack cThenG()
{
    MidiTrack track;
    addBlock(track, 0.0, 4.0, {48, 52, 55, 60, 64});
    addBlock(track, 4.0, 4.0, {43, 47, 50, 55, 59, 67});
    return track;
}

} // namespace

TEST_CASE("a chord strummed on every beat imports as one slot", "[midiimport]")
{
    MidiTrack track;
    for (const double beat : {0.0, 1.0, 2.0, 3.0})
    {
        addBlock(track, beat, 0.5, {48, 52, 55, 60, 64});
    }
    addBlock(track, 4.0, 4.0, {43, 47, 50, 55, 59, 67});

    const auto slots = slotsOf({.tracks = {track}, .meter = {}});

    REQUIRE(slots.size() == 2);
    CHECK(math::almostEqual(slots[0].lengthBeats, 4.0));
    CHECK(math::almostEqual(slots[1].lengthBeats, 4.0));
}

TEST_CASE("imported rests follow the file meter", "[midiimport]")
{
    MidiTrack track;
    addBlock(track, 0.0, 1.0, {48, 52, 55, 60, 64});
    addBlock(track, 6.0, 3.0, {43, 47, 50, 55, 59, 67});
    const theory::Meter threeFour{.changes = {{.startBeats = 0.0, .numerator = 3, .denominator = 4}}};

    const auto slots = slotsOf({.tracks = {track}, .meter = threeFour});

    REQUIRE(slots.size() == 3);
    CHECK_FALSE(slots[1].chord.has_value());
    CHECK(math::almostEqual(slots[1].lengthBeats, 3.0));
}

TEST_CASE("an imported arpeggio ends at the bar line of the file meter", "[midiimport]")
{
    MidiTrack track;
    addBlock(track, 0.0, 1.0, {48});
    addBlock(track, 1.0, 1.0, {52});
    addBlock(track, 2.0, 1.0, {55});
    addBlock(track, 3.0, 1.0, {59});
    const theory::Meter threeFour{.changes = {{.startBeats = 0.0, .numerator = 3, .denominator = 4}}};

    const auto slots = slotsOf({.tracks = {track}, .meter = threeFour});

    REQUIRE(slots.size() == 2);
    CHECK(math::almostEqual(slots[0].lengthBeats, 3.0));
    CHECK(math::almostEqual(slots[1].lengthBeats, 1.0));
}

TEST_CASE("an imported chord with a slightly early first note starts on the bar line", "[midiimport]")
{
    MidiTrack track;
    double start = 0.0;
    for (const std::int32_t note : {48, 52, 55, 60, 43, 50, 55, 59})
    {
        addBlock(track, start, 1.0, {note});
        start += 1.0;
    }
    track.events[4].startBeats -= 0.02;

    const auto slots = slotsOf({.tracks = {track}, .meter = {}});

    REQUIRE(slots.size() == 2);
    CHECK(math::almostEqual(slots[0].lengthBeats, 4.0));
    CHECK(math::almostEqual(slots[1].lengthBeats, 4.0));
}

TEST_CASE("imported chords keep their snapped timing", "[midiimport]")
{
    const auto slots = slotsOf({.tracks = {cThenG()}, .meter = {}});

    REQUIRE(slots.size() == 2);
    CHECK(slots[0].chord.has_value());
    CHECK(math::almostEqual(slots[0].lengthBeats, 4.0));
    CHECK(math::almostEqual(slots[1].lengthBeats, 4.0));
}

TEST_CASE("imported chords come from the chosen track", "[midiimport]")
{
    MidiTrack quiet;
    addBlock(quiet, 0.0, 8.0, {40});
    const MidiFileContents contents{.tracks = {quiet, cThenG()}, .meter = {}};

    CHECK(slotsOf(contents, 0).size() == 1);
    CHECK(slotsOf(contents, 1).size() == 2);
}

TEST_CASE("all tracks import the notes of every track together", "[midiimport]")
{
    MidiTrack bass;
    addBlock(bass, 0.0, 4.0, {36});
    MidiTrack guitar;
    addBlock(guitar, 0.0, 4.0, {52, 55});
    const MidiFileContents contents{.tracks = {bass, guitar}, .meter = {}};

    MidiTrack merged;
    addBlock(merged, 0.0, 4.0, {36, 52, 55});

    const auto slots = slotsOf(contents, std::nullopt);

    REQUIRE(slots.size() == 1);
    CHECK(slots == slotsOf({.tracks = {merged}, .meter = {}}));
    CHECK(slots != slotsOf(contents, 1));
}

TEST_CASE("an imported open chord keeps its notes", "[midiimport]")
{
    MidiTrack openC;
    addBlock(openC, 0.0, 4.0, {48, 52, 55, 60, 64});

    const auto slots = slotsOf({.tracks = {openC}, .meter = {}});

    REQUIRE(slots.size() == 1);
    REQUIRE(slots[0].chord.has_value());
    CHECK(slots[0].chord->midiNotes == std::vector<std::int32_t>{48, 52, 55, 60, 64});
    CHECK(slots[0].chord->shape.has_value());
    CHECK(slots[0].chord->name.has_value());
}

TEST_CASE("imported single notes keep the played note", "[midiimport]")
{
    MidiTrack melody;
    addBlock(melody, 0.0, 1.0, {64});
    addBlock(melody, 1.0, 1.0, {67});

    const auto slots = slotsOf({.tracks = {melody}, .meter = {}});

    REQUIRE(slots.size() == 2);
    REQUIRE(slots[0].chord.has_value());
    CHECK(slots[0].chord->midiNotes == std::vector<std::int32_t>{64});
    REQUIRE(slots[1].chord.has_value());
    CHECK(slots[1].chord->midiNotes == std::vector<std::int32_t>{67});
}

TEST_CASE("imported chords past the bars left are counted as left out", "[midiimport]")
{
    MidiTrack track = cThenG();
    addBlock(track, 12.0, 4.0, {45, 52, 57, 60, 64});

    const auto imported = importedSlots({.tracks = {track}, .meter = {}}, 0, kQuarterGrid, testdata::kTwoBars,
                                        shippedCatalogue(), {}, guitar::VoicingSetup{});

    CHECK(imported.slots.size() == 2);
    CHECK(imported.leftOut == 2);
}

TEST_CASE("a section from a file is named after it", "[midiimport]")
{
    CHECK(sectionNameFor(juce::File("/tmp/My Riff.mid")) == "My Riff");
    CHECK(sectionNameFor(juce::File("/tmp/   .mid")) == "Imported");
}

TEST_CASE("the left out message counts what didn't fit", "[midiimport]")
{
    CHECK(leftOutMessage(1) == "The section is full, so the last chord or rest was left out.");
    CHECK(leftOutMessage(3) == "The section is full, so the last 3 chords and rests were left out.");
}

TEST_CASE("the left out message for chords doesn't mention rests", "[midiimport]")
{
    CHECK(leftOutChordsMessage(1) == "The section is full, so the last chord was left out.");
    CHECK(leftOutChordsMessage(3) == "The section is full, so the last 3 chords were left out.");
}

TEST_CASE("a file in common time keeps the song meter", "[midiimport]")
{
    const theory::Meter commonTime{.changes = {{.startBeats = 0.0, .numerator = 4, .denominator = 4}}};

    CHECK_FALSE(sectionMeterFor(commonTime, {}).has_value());
}

TEST_CASE("a file meter that differs from the song becomes the section meter", "[midiimport]")
{
    const theory::Meter threeFour{.changes = {{.startBeats = 0.0, .numerator = 3, .denominator = 4}}};

    CHECK(sectionMeterFor(threeFour, {}) == threeFour);
}

TEST_CASE("a file without a time signature keeps the song meter", "[midiimport]")
{
    const theory::Meter threeFour{.changes = {{.startBeats = 0.0, .numerator = 3, .denominator = 4}}};

    CHECK_FALSE(sectionMeterFor({}, threeFour).has_value());
}
