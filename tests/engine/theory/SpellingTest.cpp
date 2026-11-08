// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/Spelling.h"

#include "TestCatalogueJson.h"
#include "TestHelpers.h"
#include "engine/theory/Constants.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::theory;

TEST_CASE("tonic spelling minimises accidentals and prefers flats on ties", "[spelling]")
{
    const auto& catalogue = testdata::testCatalogue();
    const auto& major = *catalogue.scale("major");
    const auto& minor = *catalogue.scale("aeolian");

    CHECK(tonicSpelling(1, major) == Note(Letter::D, kFlat));
    CHECK(tonicSpelling(6, major) == Note(Letter::G, kFlat));
    CHECK(tonicSpelling(8, major) == Note(Letter::A, kFlat));
    CHECK(tonicSpelling(11, major) == Note(Letter::B, kNatural));
    CHECK(tonicSpelling(0, major) == Note(Letter::C, kNatural));
    CHECK(tonicSpelling(6, minor) == Note(Letter::F, kSharp));
    CHECK(tonicSpelling(3, minor) == Note(Letter::E, kFlat));
    CHECK(tonicSpelling(10, minor) == Note(Letter::B, kFlat));
}

TEST_CASE("in-scale pitch classes take the key's spelling", "[spelling]")
{
    const auto& catalogue = testdata::testCatalogue();
    const SpellingContext eFlatMajor{Scale(Note(Letter::E, kFlat), *catalogue.scale("major"))};
    CHECK(spell(3, eFlatMajor) == Note(Letter::E, kFlat));
    CHECK(spell(8, eFlatMajor) == Note(Letter::A, kFlat));

    const SpellingContext fSharpMajor{Scale(Note(Letter::F, kSharp), *catalogue.scale("major"))};
    CHECK(spell(5, fSharpMajor) == Note(Letter::E, kSharp));
}

TEST_CASE("out-of-scale pitch classes use the chromatic table", "[spelling]")
{
    const auto& catalogue = testdata::testCatalogue();
    const SpellingContext cMajor{Scale(Note(Letter::C, kNatural), *catalogue.scale("major"))};
    CHECK(spell(1, cMajor) == Note(Letter::D, kFlat));
    CHECK(spell(3, cMajor) == Note(Letter::E, kFlat));
    CHECK(spell(6, cMajor) == Note(Letter::F, kSharp));
    CHECK(spell(8, cMajor) == Note(Letter::A, kFlat));
    CHECK(spell(10, cMajor) == Note(Letter::B, kFlat));

    const SpellingContext eFlatMajor{Scale(Note(Letter::E, kFlat), *catalogue.scale("major"))};
    CHECK(spell(4, eFlatMajor) == Note(Letter::E, kNatural));

    const SpellingContext dDorian{Scale(Note(Letter::D, kNatural), *catalogue.scale("dorian"))};
    CHECK(spell(11, dDorian) == Note(Letter::B, kNatural));
    CHECK(spell(10, dDorian) == Note(Letter::B, kFlat));
}

TEST_CASE("without a key scale-aware spelling uses the common mixed table", "[spelling]")
{
    constexpr SpellingContext kNone{};
    CHECK(spell(1, kNone) == Note(Letter::C, kSharp));
    CHECK(spell(3, kNone) == Note(Letter::E, kFlat));
    CHECK(spell(6, kNone) == Note(Letter::F, kSharp));
    CHECK(spell(8, kNone) == Note(Letter::A, kFlat));
    CHECK(spell(10, kNone) == Note(Letter::B, kFlat));
}

TEST_CASE("sharp and flat policies override the key", "[spelling]")
{
    const auto& catalogue = testdata::testCatalogue();
    const SpellingContext eFlatMajor{Scale(Note(Letter::E, kFlat), *catalogue.scale("major"))};
    CHECK(spell(3, eFlatMajor, SpellingPolicy::Sharps) == Note(Letter::D, kSharp));
    CHECK(spell(1, eFlatMajor, SpellingPolicy::Flats) == Note(Letter::D, kFlat));
    CHECK(spell(4, eFlatMajor, SpellingPolicy::Flats) == Note(Letter::E, kNatural));
}

TEST_CASE("a chord respelled in a key takes the key's root spelling", "[spelling]")
{
    const SpellingContext abMajor{testdata::key(Letter::A, kFlat, "major")};

    CHECK(respell(testdata::chordOf("G#m"), abMajor) == testdata::chordOf("Abm"));
    CHECK(respell(testdata::chordOf("C/E"), abMajor) == testdata::chordOf("C/E"));
}

TEST_CASE("a respelled slash bass keeps its spelling as a chord tone", "[spelling]")
{
    const SpellingContext cMajor{testdata::key(Letter::C, kNatural, "major")};

    CHECK(respell(testdata::chordOf("E/G#"), cMajor) == testdata::chordOf("E/G#"));
}

TEST_CASE("a chord respelled with flats takes a flat root", "[spelling]")
{
    CHECK(respell(testdata::chordOf("C#/F"), {}, SpellingPolicy::Flats) == testdata::chordOf("Db/F"));
}

TEST_CASE("a note that needs a double accidental takes the simpler name", "[spelling]")
{
    CHECK(withoutDoubleAccidental(Note(Letter::F, kDoubleSharp), {}, SpellingPolicy::Sharps) ==
          Note(Letter::G, kNatural));
    CHECK(withoutDoubleAccidental(Note(Letter::C, kDoubleFlat), {}, SpellingPolicy::Flats) == Note(Letter::B, kFlat));
    CHECK(withoutDoubleAccidental(Note(Letter::E, kSharp), {}, SpellingPolicy::Flats) == Note(Letter::E, kSharp));
}
