// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/Voicing.h"

#include "TestHelpers.h"
#include "engine/theory/Constants.h"
#include "plugin/AuditionPlayer.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;

namespace
{

theory::ScaleType scaleType(const std::initializer_list<theory::Interval> formula)
{
    theory::ScaleType type;
    type.formula = formula;
    return type;
}

} // namespace

TEST_CASE("a scale run climbs one octave from the tonic", "[voicing]")
{
    const auto major =
        scaleType({theory::kPerfectUnison, theory::kMajorSecond, theory::kMajorThird, theory::kPerfectFourth,
                   theory::kPerfectFifth, theory::kMajorSixth, theory::kMajorSeventh});
    CHECK(scaleRun(theory::Scale(theory::Note(theory::Letter::C, theory::kNatural), major)) ==
          std::vector<std::vector<int>>{{60}, {62}, {64}, {65}, {67}, {69}, {71}, {72}});

    const auto minorPentatonic =
        scaleType({theory::kPerfectUnison, theory::kMinorThird, theory::kPerfectFourth, theory::kPerfectFifth,
                   theory::kMinorSeventh});
    CHECK(scaleRun(theory::Scale(theory::Note(theory::Letter::A, theory::kNatural), minorPentatonic)) ==
          std::vector<std::vector<int>>{{69}, {72}, {74}, {76}, {79}, {81}});
}

TEST_CASE("a chord tone above the MIDI range plays as the top note", "[voicing]")
{
    using theory::Interval;
    const theory::Chord chord(
        theory::Note(theory::Letter::C, theory::kNatural),
        {theory::kPerfectUnison, theory::kMajorThird, theory::kPerfectFifth, Interval(80)});
    const auto [events] =
        makeAuditionSnapshot(MidiClip{.name = "test", .chords = {blockVoicing(chord)}, .beatsPerChord = 1.0});

    std::vector<int> noteOns;
    for (const auto& [beat, message] : events)
    {
        if (message.isNoteOn())
        {
            noteOns.push_back(message.getNoteNumber());
        }
    }
    CHECK(noteOns == std::vector<int>{48, 52, 55, theory::kHighestMidiNote});
}

TEST_CASE("chords play their best guitar shape", "[voicing]")
{
    const auto& catalogue = testdata::shippedCatalogue();
    GuitarSetup setup;
    const auto [notes, shape] = voiceChord(testdata::chordOf("C"), catalogue, setup);
    REQUIRE(shape.has_value());
    CHECK(guitar::formatShape(*shape) == "x32010");
    CHECK(notes == std::vector{48, 52, 55, 60, 64});

    setup.profile.capo = 2;
    const auto [notes2, shape2] = voiceChord(testdata::chordOf("D"), catalogue, setup);
    REQUIRE(shape2.has_value());
    CHECK(guitar::formatShape(*shape2) == "x32010");
    CHECK(notes2 == std::vector{50, 54, 57, 62, 66});
}

TEST_CASE("a chord with no position falls back to block voicing", "[voicing]")
{
    const auto cSharp = testdata::chordOf("C#");
    GuitarSetup firstFretOnly;
    firstFretOnly.profile.highestFret = 1;
    const auto [notes, shape] = voiceChord(cSharp, testdata::shippedCatalogue(), firstFretOnly);
    CHECK_FALSE(shape.has_value());
    CHECK(notes == blockVoicing(cSharp));
}

TEST_CASE("voicing several chords reports the ones without a shape", "[voicing]")
{
    GuitarSetup oneFinger;
    oneFinger.profile.maxFingers = 1;
    const auto cSharp = testdata::chordOf("C#");
    const auto [notes, unplaced] =
        voiceChords({testdata::chordOf("Em"), cSharp}, testdata::shippedCatalogue(), oneFinger);
    CHECK(unplaced == std::vector<std::size_t>{1});
    REQUIRE(notes.size() == 2);
    CHECK(notes[1] == blockVoicing(cSharp));
}
