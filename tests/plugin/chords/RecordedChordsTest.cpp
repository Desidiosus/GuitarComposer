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
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace testdata;
using analysis::DetectionMode;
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

std::vector<RecordedChord> recordedChordsOf(const std::vector<NoteEvent>& notes,
                                            const DetectionMode mode = DetectionMode::Simple,
                                            const std::optional<theory::Scale>& scale = std::nullopt)
{
    return recordedChords({.notes = notes}, mode, scale, shippedCatalogue(), {});
}

std::vector<std::string> chordLabelsOf(const std::vector<NoteEvent>& notes,
                                       const DetectionMode mode = DetectionMode::Simple)
{
    std::vector<std::string> labels;
    for (const auto& recorded : recordedChordsOf(notes, mode))
    {
        labels.push_back(recorded.text.label);
    }
    return labels;
}

RecordedChord onlyChordOf(const std::vector<std::int32_t>& notes)
{
    const auto chords = recordedChordsOf(playedNotes({notes}));
    REQUIRE(chords.size() == 1);
    return chords.front();
}

} // namespace

TEST_CASE("recorded chords and single notes keep the order played", "[recorded-chords]")
{
    CHECK(chordLabelsOf(playedNotes({{57, 60, 64}, {64}, {53, 57, 60}})) ==
          std::vector<std::string>{"Am", "E unison", "F"});
}

TEST_CASE("recorded chords take their numerals from the song scale", "[recorded-chords]")
{
    const auto chords = recordedChordsOf(playedNotes({{57, 60, 64}}), DetectionMode::Simple, testdata::cMajor());

    REQUIRE(chords.size() == 1);
    CHECK(chords.front().text.numeral.text() == "vi");
}

TEST_CASE("only complex detection makes a chord of a recorded arpeggio", "[recorded-chords]")
{
    const auto arpeggio = playedNotes({{57}, {60}, {64}, {69}});

    CHECK(chordLabelsOf(arpeggio, DetectionMode::Simple).size() == 4);
    CHECK(chordLabelsOf(arpeggio, DetectionMode::Complex) == std::vector<std::string>{"Am"});
}

TEST_CASE("a note and its octave are single notes but a fifth is a chord", "[recorded-chords]")
{
    const auto chords = recordedChordsOf(playedNotes({{64}, {52, 64}, {52, 59}, {57, 60, 64}}));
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

TEST_CASE("chords are the same only at indices where they start at the same time", "[recorded-chords]")
{
    const auto before = recordedChordsOf(playedNotes({{57, 60, 64}, {64}, {53, 57, 60}}));
    const auto after = recordedChordsOf(playedNotes({{57, 60, 64}, {}, {53, 57, 60}}));

    CHECK(areSameChords(before, after, std::vector<std::size_t>{0}));
    CHECK_FALSE(areSameChords(before, after, std::vector<std::size_t>{1}));
    CHECK_FALSE(areSameChords(before, after, std::vector<std::size_t>{0, 1}));
}

TEST_CASE("a recorded chord that gains a note is still the same chord", "[recorded-chords]")
{
    const auto before = recordedChordsOf(playedNotes({{57, 60, 64}}));
    const auto after = recordedChordsOf(playedNotes({{57, 60, 64, 67}}));

    CHECK(areSameChords(before, after, std::vector<std::size_t>{0}));
}
