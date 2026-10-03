// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/Scale.h"

#include "TestCatalogueJson.h"
#include "engine/theory/Constants.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::theory;

TEST_CASE("scales spell their notes from the tonic", "[scale]")
{
    const auto& catalogue = testdata::testCatalogue();

    const Scale cMajor(Note(Letter::C, kNatural), *catalogue.scale("major"));
    CHECK(cMajor.notes() == std::vector<Note>{Note(Letter::C, kNatural), Note(Letter::D, kNatural),
                                              Note(Letter::E, kNatural), Note(Letter::F, kNatural),
                                              Note(Letter::G, kNatural), Note(Letter::A, kNatural),
                                              Note(Letter::B, kNatural)});

    const Scale ebDorian(Note(Letter::E, kFlat), *catalogue.scale("dorian"));
    CHECK(ebDorian.notes() == std::vector<Note>{Note(Letter::E, kFlat), Note(Letter::F, kNatural),
                                                Note(Letter::G, kFlat), Note(Letter::A, kFlat),
                                                Note(Letter::B, kFlat), Note(Letter::C, kNatural),
                                                Note(Letter::D, kFlat)});

    const Scale fSharpLydian(Note(Letter::F, kSharp), *catalogue.scale("lydian"));
    CHECK(fSharpLydian.noteOf(5) == Note(Letter::E, kSharp));
}

TEST_CASE("scales answer membership and degree questions", "[scale]")
{
    const auto& catalogue = testdata::testCatalogue();
    const Scale ebDorian(Note(Letter::E, kFlat), *catalogue.scale("dorian"));

    CHECK(ebDorian.contains(6));
    CHECK_FALSE(ebDorian.contains(7));
    CHECK(ebDorian.degreeOf(6) == 3);
    CHECK_FALSE(ebDorian.degreeOf(7).has_value());
    CHECK_FALSE(ebDorian.noteOf(7).has_value());
    CHECK(ebDorian.size() == 7);

    const Scale dPentatonic(Note(Letter::D, kNatural), *catalogue.scale("major-pentatonic"));
    CHECK(dPentatonic.pitchClasses() == PitchClassSet::of({2, 4, 6, 9, 11}));
}

TEST_CASE("only scales with one note per letter are heptatonic", "[scale]")
{
    const auto& catalogue = testdata::testCatalogue();
    CHECK(Scale(Note(), *catalogue.scale("major")).isHeptatonic());
    CHECK(Scale(Note(), *catalogue.scale("harmonic-minor")).isHeptatonic());
    CHECK_FALSE(Scale(Note(), *catalogue.scale("major-pentatonic")).isHeptatonic());
    CHECK_FALSE(Scale(Note(), *catalogue.scale("blues")).isHeptatonic());
}
