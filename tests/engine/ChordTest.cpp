// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/Chord.h"

#include "engine/theory/Constants.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::theory;

TEST_CASE("chord formulas are normalised", "[chord]")
{
    const Chord chord(Note(Letter::C, kNatural), {kPerfectFifth, kMajorThird, kMajorThird});
    CHECK(chord.formula() == std::vector<Interval>{kPerfectUnison, kMajorThird, kPerfectFifth});
}

TEST_CASE("chords spell their notes from the root", "[chord]")
{
    const Chord dSeventh(Note(Letter::D, kNatural),
                         {kPerfectUnison, kMajorThird, kPerfectFifth, kMinorSeventh});
    CHECK(dSeventh.notes() == std::vector<Note>{Note(Letter::D, kNatural), Note(Letter::F, kSharp),
                                                Note(Letter::A, kNatural), Note(Letter::C, kNatural)});
}

TEST_CASE("chords expose root-relative and absolute pitch classes", "[chord]")
{
    const Chord cMinorSeventh(Note(Letter::C, kNatural),
                              {kPerfectUnison, kMinorThird, kPerfectFifth, kMinorSeventh});
    CHECK(cMinorSeventh.rootRelativeMask() == PitchClassSet::of({0, 3, 7, 10}));

    const Chord dOverFSharp(Note(Letter::D, kNatural), {kPerfectUnison, kMajorThird, kPerfectFifth},
                            Note(Letter::F, kSharp));
    CHECK(dOverFSharp.pitchClasses() == PitchClassSet::of({2, 6, 9}));
    CHECK(dOverFSharp.bassPitchClass() == 6);
    CHECK(dOverFSharp.withoutBass().bassPitchClass() == 2);

    const Chord cOverD(Note(Letter::C, kNatural), {kPerfectUnison, kMajorThird, kPerfectFifth},
                       Note(Letter::D, kNatural));
    CHECK(cOverD.pitchClasses() == PitchClassSet::of({0, 2, 4, 7}));
}

TEST_CASE("a transposed chord keeps its formula and moves its bass", "[chord]")
{
    const Chord dOverFSharp(Note(Letter::D, kNatural), {kPerfectUnison, kMajorThird, kPerfectFifth},
                            Note(Letter::F, kSharp));
    const auto up = dOverFSharp.transposed(kMajorSecond);
    CHECK(up.root() == Note(Letter::E, kNatural));
    CHECK(up.formula() == dOverFSharp.formula());
    CHECK(up.bass() == Note(Letter::G, kSharp));
}

TEST_CASE("a bass equal to the root is not a slash bass", "[chord]")
{
    const Chord chord(Note(Letter::C, kNatural), {kPerfectUnison, kMajorThird, kPerfectFifth},
                      Note(Letter::C, kNatural));
    CHECK_FALSE(chord.bass().has_value());
    CHECK(chord.hasInterval(kMajorThird));
    CHECK_FALSE(chord.hasInterval(kMinorThird));
}
