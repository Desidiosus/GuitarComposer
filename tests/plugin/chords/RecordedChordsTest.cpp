// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/RecordedChords.h"

#include "GuitarTestData.h"
#include "MidiPitches.h"
#include "TestHelpers.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace testdata;
using analysis::NoteEvent;

namespace
{

std::vector<NoteEvent> playedNotes(const std::initializer_list<std::vector<std::int32_t>> chords)
{
    std::vector<NoteEvent> notes;
    double start = 0.0;
    for (const auto& chord : chords)
    {
        for (const std::int32_t note : chord)
        {
            notes.push_back({.startBeats = start, .durationBeats = 1.0, .note = note});
        }
        start += 1.0;
    }
    return notes;
}

std::vector<std::string> chordLabelsOf(const std::vector<NoteEvent>& notes)
{
    std::vector<std::string> labels;
    for (const auto& recorded : recordedChords(notes, {}, std::nullopt, shippedCatalogue(), {}))
    {
        labels.push_back(recorded.text.label);
    }
    return labels;
}

RecordedChord onlyChordOf(const std::vector<std::int32_t>& notes)
{
    const auto chords = recordedChords(playedNotes({notes}), {}, std::nullopt, shippedCatalogue(), {});
    REQUIRE(chords.size() == 1);
    return chords.front();
}

} // namespace

TEST_CASE("recorded chords and single notes keep the order played", "[recorded-chords]")
{
    CHECK(chordLabelsOf(playedNotes({{57, 60, 64}, {64}, {53, 57, 60}})) ==
          std::vector<std::string>{"Am", "E unison", "F"});
}

TEST_CASE("a recorded arpeggio that starts slightly before the bar line is one chord", "[recorded-chords]")
{
    auto notes = playedNotes({{48}, {52}, {55}, {60}, {45}, {48}, {52}, {57}});
    notes[4].startBeats -= 0.1;

    CHECK(chordLabelsOf(notes) == std::vector<std::string>{"C", "Am"});
}

TEST_CASE("the last sixteenth note of a recorded bar stays in the chord of that bar", "[recorded-chords]")
{
    auto notes = playedNotes({{48}, {52}, {55}, {67}, {45}, {48}, {52}, {57}});
    notes[3].startBeats = 3.75;
    notes[3].durationBeats = 0.25;

    CHECK(chordLabelsOf(notes) == std::vector<std::string>{"C", "Am"});
}

TEST_CASE("recorded chords take their numerals from the song scale", "[recorded-chords]")
{
    const auto chords = recordedChords(playedNotes({{57, 60, 64}}), {}, testdata::cMajor(), shippedCatalogue(), {});

    REQUIRE(chords.size() == 1);
    CHECK(chords.front().text.numeral.text() == "vi");
}

TEST_CASE("a note and its octave are single notes but a fifth is a chord", "[recorded-chords]")
{
    const auto chords =
        recordedChords(playedNotes({{64}, {52, 64}, {52, 59}, {57, 60, 64}}), {}, std::nullopt, shippedCatalogue(), {});
    REQUIRE(chords.size() == 4);
    CHECK(isSingleNote(chords[0]));
    CHECK(isSingleNote(chords[1]));
    CHECK_FALSE(isSingleNote(chords[2]));
    CHECK_FALSE(isSingleNote(chords[3]));
}

TEST_CASE("a playable triad is filled out only when played as guitar chords", "[recorded-chords]")
{
    const auto recordedChord = onlyChordOf({kC4, kE4, kG4});

    const auto filledOutChord = chordForSection(recordedChord, true, shippedCatalogue(), shippedSetup());
    CHECK(shapeTextOf(filledOutChord) == "x35553");
    CHECK(chordToPlay(recordedChord, true, shippedCatalogue(), shippedSetup()) == filledOutChord);

    CHECK(shapeTextOf(chordForSection(recordedChord, false, shippedCatalogue(), shippedSetup())) == "xxx553");
    CHECK(chordToPlay(recordedChord, false, shippedCatalogue(), shippedSetup()).midiNotes ==
          std::vector{kC4, kE4, kG4});
}

TEST_CASE("a recorded chord one hand can't play goes into a section as a full shape", "[recorded-chords]")
{
    const std::vector highTriad{kC5, kE5, kG5};
    const std::vector nineNotes{kC2, kE2, kG2, kC3, kE3, kG3, kC4, kE4, kG4};

    for (const bool playAsGuitarChords : {true, false})
    {
        INFO("play as guitar chords: " << playAsGuitarChords);
        const auto shapeTextInSection = [playAsGuitarChords](const std::vector<std::int32_t>& notes)
        {
            return shapeTextOf(
                chordForSection(onlyChordOf(notes), playAsGuitarChords, shippedCatalogue(), shippedSetup()));
        };
        CHECK(shapeTextInSection(highTriad) == "8-10-10-9-8-8");
        CHECK(shapeTextInSection(nineNotes) == "x32010");
    }
    CHECK(chordToPlay(onlyChordOf(highTriad), false, shippedCatalogue(), shippedSetup()).midiNotes == highTriad);
}

TEST_CASE("a recorded single note stays as played with guitar chords on", "[recorded-chords]")
{
    const std::vector octaves{kE2, kE6};

    CHECK(chordToPlay(onlyChordOf(octaves), true, shippedCatalogue(), shippedSetup()).midiNotes == octaves);
}

TEST_CASE("deleting recorded chords removes only their notes", "[recorded-chords]")
{
    const auto notes = playedNotes({{57, 60, 64}, {64}, {53, 57, 60}, {55, 59, 62}});
    const auto chords = recordedChords(notes, {}, std::nullopt, shippedCatalogue(), {});

    CHECK(chordLabelsOf(withoutChords(notes, chords, std::vector<std::size_t>{1, 3})) ==
          std::vector<std::string>{"Am", "F"});
}

TEST_CASE("deleting a strummed chord removes all of its notes", "[recorded-chords]")
{
    auto notes = playedNotes({{57, 60, 64}});
    for (const auto& [start, note] : {std::pair{1.0000006, 53}, std::pair{1.00002, 57}, std::pair{1.00004, 60}})
    {
        notes.push_back({.startBeats = start, .durationBeats = 1.0, .note = note});
    }
    const auto chords = recordedChords(notes, {}, std::nullopt, shippedCatalogue(), {});

    REQUIRE(chords.size() == 2);
    CHECK(withoutChords(notes, chords, std::vector<std::size_t>{1}) == playedNotes({{57, 60, 64}}));
}

TEST_CASE("deleting a chord longer than a beat removes all of it", "[recorded-chords]")
{
    constexpr NoteEvent kLongNote{.startBeats = 0.0, .durationBeats = 3.0, .note = 57};
    constexpr NoteEvent kNextNote{.startBeats = 3.0, .durationBeats = 1.0, .note = 64};
    const std::vector notes{kLongNote, kNextNote};
    const auto chords = recordedChords(notes, {}, std::nullopt, shippedCatalogue(), {});

    REQUIRE(chords.size() == 2);
    CHECK(withoutChords(notes, chords, std::vector<std::size_t>{0}) == std::vector{kNextNote});
}

TEST_CASE("deleting a chord changes which chord the later indices hold", "[recorded-chords]")
{
    const auto notes = playedNotes({{57, 60, 64}, {64}, {53, 57, 60}});
    const auto before = recordedChords(notes, {}, std::nullopt, shippedCatalogue(), {});
    const auto after = recordedChords(withoutChords(notes, before, std::vector<std::size_t>{1}), {}, std::nullopt,
                                      shippedCatalogue(), {});

    CHECK(areSameChords(before, after, std::vector<std::size_t>{0}));
    CHECK_FALSE(areSameChords(before, after, std::vector<std::size_t>{1}));
    CHECK_FALSE(areSameChords(before, after, std::vector<std::size_t>{0, 1}));
}

TEST_CASE("a recorded chord that gains a note is still the same chord", "[recorded-chords]")
{
    const auto before = recordedChords(playedNotes({{57, 60, 64}}), {}, std::nullopt, shippedCatalogue(), {});
    const auto after = recordedChords(playedNotes({{57, 60, 64, 67}}), {}, std::nullopt, shippedCatalogue(), {});

    CHECK(areSameChords(before, after, std::vector<std::size_t>{0}));
}

TEST_CASE("deleting a chord keeps the chords that share a ringing note", "[recorded-chords]")
{
    constexpr NoteEvent kRingingBass{.startBeats = 0.0, .durationBeats = 3.0, .note = 48};
    auto notes = playedNotes({{52, 55}, {53, 57}, {52, 55}});
    notes.push_back(kRingingBass);
    const auto chords = recordedChords(notes, {}, std::nullopt, shippedCatalogue(), {});
    REQUIRE(chordLabelsOf(notes) == std::vector<std::string>{"C", "F/C", "C"});

    const auto labelsWithout = [&](const std::size_t deleted)
    { return chordLabelsOf(withoutChords(notes, chords, std::vector{deleted})); };

    CHECK(labelsWithout(0) == std::vector<std::string>{"F/C", "C"});
    CHECK(labelsWithout(1) == std::vector<std::string>{"C", "C"});
    CHECK(labelsWithout(2) == std::vector<std::string>{"C", "F/C"});
}
