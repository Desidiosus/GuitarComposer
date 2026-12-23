// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/harmony/Diatonic.h"

#include "TestCatalogueJson.h"
#include "TestHelpers.h"
#include "engine/theory/Constants.h"
#include "engine/theory/chords/ChordParser.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <ranges>
#include <vector>

using namespace guitarcomposer::theory;
using namespace testdata;

namespace
{

std::vector<Chord> chordsOf(const std::vector<DiatonicChord>& diatonic)
{
    return diatonic | std::views::transform(&DiatonicChord::chord) | std::ranges::to<std::vector>();
}

std::vector<std::int32_t> degreesOf(const std::vector<DiatonicChord>& diatonic)
{
    return diatonic | std::views::transform(&DiatonicChord::degree) | std::ranges::to<std::vector>();
}

} // namespace

TEST_CASE("major-scale triads and sevenths", "[diatonic]")
{
    const Scale cMajor(Note(Letter::C, kNatural), *testCatalogue().scale("major"));
    CHECK(chordsOf(diatonicChords(cMajor, DiatonicChordType::Triads)) ==
          std::vector<Chord>{chordOf("C"), chordOf("Dm"), chordOf("Em"), chordOf("F"), chordOf("G"), chordOf("Am"),
                             chordOf("Bdim")});
    CHECK(chordsOf(diatonicChords(cMajor, DiatonicChordType::Sevenths)) ==
          std::vector<Chord>{chordOf("Cmaj7"), chordOf("Dm7"), chordOf("Em7"), chordOf("Fmaj7"), chordOf("G7"),
                             chordOf("Am7"), chordOf("Bm7b5")});
}

TEST_CASE("extended chord types take scale tones by letter", "[diatonic]")
{
    const Scale cMajor(Note(Letter::C, kNatural), *testCatalogue().scale("major"));
    CHECK(diatonicChords(cMajor, DiatonicChordType::Ninths)[2].chord == chordOf("Em7b9"));
    CHECK(diatonicChords(cMajor, DiatonicChordType::Thirteenths)[0].chord ==
          Chord(Note(Letter::C, kNatural), {kPerfectUnison, kMajorThird, kPerfectFifth, kMajorSeventh, kMajorNinth,
                                            kPerfectEleventh, kMajorThirteenth}));
    CHECK(diatonicChords(cMajor, DiatonicChordType::Elevenths)[3].chord == chordOf("Fmaj9#11"));
}

TEST_CASE("harmonic minor gives a diminished seventh and an augmented major seventh", "[diatonic]")
{
    const Scale aHarmonicMinor(Note(Letter::A, kNatural), *testCatalogue().scale("harmonic-minor"));
    const auto sevenths = diatonicChords(aHarmonicMinor, DiatonicChordType::Sevenths);
    REQUIRE(sevenths.size() == 7);
    CHECK(sevenths[6].chord == chordOf("G#dim7"));
    CHECK(sevenths[2].chord == chordOf("Cmaj7#5"));
}

TEST_CASE("degrees whose chord type does not fit are omitted", "[diatonic]")
{
    const Scale cPentatonic(Note(Letter::C, kNatural), *testCatalogue().scale("major-pentatonic"));
    const auto triads = diatonicChords(cPentatonic, DiatonicChordType::Triads);
    CHECK(degreesOf(triads) == std::vector<std::int32_t>{1, 5});
    CHECK(chordsOf(triads) == std::vector<Chord>{chordOf("C"), chordOf("Am")});
    CHECK(chordsOf(diatonicChords(cPentatonic, DiatonicChordType::Sevenths)) == std::vector<Chord>{chordOf("Am7")});
    CHECK(degreesOf(diatonicChords(cPentatonic, DiatonicChordType::Sus2)) == std::vector<std::int32_t>{1, 2, 4});
}

TEST_CASE("sus chord types replace the third", "[diatonic]")
{
    const Scale cMajor(Note(Letter::C, kNatural), *testCatalogue().scale("major"));
    CHECK(degreesOf(diatonicChords(cMajor, DiatonicChordType::Sus2)) == std::vector<std::int32_t>{1, 2, 4, 5, 6});
    CHECK(degreesOf(diatonicChords(cMajor, DiatonicChordType::Sus4)) == std::vector<std::int32_t>{1, 2, 3, 5, 6, 7});
    CHECK(diatonicChords(cMajor, DiatonicChordType::Sus4)[0].chord == chordOf("Csus4"));
}

TEST_CASE("scales with two candidates for a tone prefer the natural one", "[diatonic]")
{
    const Scale cBlues(Note(Letter::C, kNatural), *testCatalogue().scale("blues"));
    CHECK(diatonicChords(cBlues, DiatonicChordType::Triads).front().chord == chordOf("Cm"));
}

TEST_CASE("a single degree builds its chord like the whole scale", "[diatonic]")
{
    const Scale cMajor(Note(Letter::C, kNatural), *testCatalogue().scale("major"));
    CHECK(diatonicChord(cMajor, 5, DiatonicChordType::Sevenths) == chordOf("G7"));
    CHECK(diatonicChord(cMajor, 7, DiatonicChordType::Triads) == chordOf("Bdim"));
    CHECK_FALSE(diatonicChord(cMajor, 8, DiatonicChordType::Triads).has_value());

    const Scale cPentatonic(Note(Letter::C, kNatural), *testCatalogue().scale("major-pentatonic"));
    CHECK_FALSE(diatonicChord(cPentatonic, 2, DiatonicChordType::Triads).has_value());
}

TEST_CASE("qualities fitting a degree stay inside the scale", "[diatonic]")
{
    const Scale cMajor(Note(Letter::C, kNatural), *testCatalogue().scale("major"));
    const auto onG = qualitiesInScale(cMajor, 5, testCatalogue());
    const auto has = [&](const std::string_view id)
    { return std::ranges::any_of(onG, [&](const ChordQuality* q) { return q->id == id; }); };
    CHECK(has("7"));
    CHECK(has("9"));
    CHECK(has("sus4"));
    CHECK_FALSE(has("maj7"));
    CHECK_FALSE(has("m"));
    CHECK(std::ranges::is_sorted(onG, {}, [](const ChordQuality* q) { return q->complexity; }));
    CHECK(qualitiesInScale(cMajor, 8, testCatalogue()).empty());
}

TEST_CASE("pentatonic and blues scales take their parent's chords", "[diatonic]")
{
    const auto aMinor = key(Letter::A, 0, "aeolian");
    CHECK(parentScaleOf(key(Letter::A, 0, "minor-pentatonic"), shippedCatalogue()) == aMinor);
    CHECK(parentScaleOf(key(Letter::A, 0, "blues"), shippedCatalogue()) == aMinor);
    CHECK(parentScaleOf(key(Letter::C, 0, "major-pentatonic"), shippedCatalogue()) == cMajor());
}

TEST_CASE("a pentatonic with a non-blue outside note keeps its own chords", "[diatonic]")
{
    const auto cKumoi = key(Letter::C, 0, "kumoi");
    CHECK(parentScaleOf(cKumoi, shippedCatalogue()) == cKumoi);
}

TEST_CASE("seven-note scales keep their own chords", "[diatonic]")
{
    const auto dDorian = key(Letter::D, 0, "dorian");
    CHECK(parentScaleOf(dDorian, shippedCatalogue()) == dDorian);
}
