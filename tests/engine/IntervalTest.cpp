// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/Interval.h"

#include "engine/theory/Constants.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <vector>

using namespace guitarcomposer::theory;

TEST_CASE("formula tokens parse into intervals", "[interval]")
{
    CHECK(parseInterval("1").value() == Interval(1));
    CHECK(parseInterval("b3").value() == Interval(3, kFlat));
    CHECK(parseInterval("#11").value() == Interval(11, kSharp));
    CHECK(parseInterval("bb7").value() == Interval(7, kDoubleFlat));
    CHECK(parseInterval("13").value() == Interval(13));
    CHECK(parseInterval("♭9").value() == Interval(9, kFlat));
    CHECK(parseInterval("♯4").value() == Interval(4, kSharp));
}

TEST_CASE("invalid formula tokens are rejected", "[interval]")
{
    CHECK_FALSE(parseInterval("").has_value());
    CHECK_FALSE(parseInterval("b").has_value());
    CHECK_FALSE(parseInterval("0").has_value());
    CHECK_FALSE(parseInterval("x3").has_value());
    CHECK_FALSE(parseInterval("3x").has_value());
}

TEST_CASE("interval tokens beyond a playable range are rejected", "[interval]")
{
    CHECK(parseInterval("15").has_value());
    CHECK_FALSE(parseInterval("16").has_value());
    CHECK_FALSE(parseInterval("2000000000").has_value());
    CHECK_FALSE(parseInterval("99999999999999999999").has_value());
    CHECK(parseInterval("##3").has_value());
    CHECK(parseInterval("bbb7").has_value());
    CHECK_FALSE(parseInterval("###3").has_value());
    CHECK_FALSE(parseInterval("bbbb3").has_value());
    CHECK_FALSE(parseInterval("##########################3").has_value());
}

TEST_CASE("intervals know their size in semitones", "[interval]")
{
    CHECK(Interval(3, kFlat).semitones() == 3);
    CHECK(Interval(3).semitones() == 4);
    CHECK(Interval(4, kSharp).semitones() == 6);
    CHECK(Interval(5, kFlat).semitones() == 6);
    CHECK(Interval(7, kDoubleFlat).semitones() == 9);
    CHECK(Interval(9).semitones() == 14);
    CHECK(Interval(11, kSharp).semitones() == 18);
    CHECK(Interval(13, kFlat).semitones() == 20);
    CHECK(Interval(9).pitchClassOffset() == 2);
    CHECK(Interval(9).simpleNumber() == 2);
}

TEST_CASE("interval qualities follow perfect and imperfect classes", "[interval]")
{
    CHECK(Interval(5).quality() == IntervalQuality::Perfect);
    CHECK(Interval(5, kFlat).quality() == IntervalQuality::Diminished);
    CHECK(Interval(5, kSharp).quality() == IntervalQuality::Augmented);
    CHECK(Interval(3, kFlat).quality() == IntervalQuality::Minor);
    CHECK(Interval(3).quality() == IntervalQuality::Major);
    CHECK(Interval(7, kDoubleFlat).quality() == IntervalQuality::Diminished);
    CHECK(Interval(9, kSharp).quality() == IntervalQuality::Augmented);
}

TEST_CASE("intervals render canonical tokens and long names", "[interval]")
{
    CHECK(Interval(11, kSharp).token() == "#11");
    CHECK(Interval(7, kDoubleFlat).token() == "bb7");
    CHECK(Interval(5).token() == "5");
    CHECK(Interval(3, kFlat).longName() == "minor third");
    CHECK(Interval(5).longName() == "perfect fifth");
    CHECK(Interval(4, kSharp).longName() == "augmented fourth");
    CHECK(Interval(1).longName() == "perfect unison");
}

TEST_CASE("transposing a note by an interval keeps the spelling", "[interval]")
{
    CHECK(transpose(Note(Letter::C, kNatural), Interval(3, kFlat)) == Note(Letter::E, kFlat));
    CHECK(transpose(Note(Letter::F, kSharp), Interval(3, kFlat)) == Note(Letter::A, kNatural));
    CHECK(transpose(Note(Letter::D, kNatural), Interval(3)) == Note(Letter::F, kSharp));
    CHECK(transpose(Note(Letter::B, kFlat), Interval(4, kSharp)) == Note(Letter::E, kNatural));
    CHECK(transpose(Note(Letter::E, kNatural), Interval(5, kSharp)) == Note(Letter::B, kSharp));
    CHECK(transpose(Note(Letter::A, kFlat), Interval(7, kDoubleFlat)) == Note(Letter::G, kDoubleFlat));
    CHECK(transpose(Note(Letter::C, kNatural), Interval(9, kFlat)) == Note(Letter::D, kFlat));
}

TEST_CASE("the interval between two spelled notes is spelled", "[interval]")
{
    CHECK(intervalBetween(Note(Letter::C, kNatural), Note(Letter::E, kFlat)) == Interval(3, kFlat));
    CHECK(intervalBetween(Note(Letter::C, kNatural), Note(Letter::F, kSharp)) == Interval(4, kSharp));
    CHECK(intervalBetween(Note(Letter::C, kNatural), Note(Letter::G, kFlat)) == Interval(5, kFlat));
    CHECK(intervalBetween(Note(Letter::E, kNatural), Note(Letter::C, kNatural)) == Interval(6, kFlat));
    CHECK(intervalBetween(Note(Letter::B, kNatural), Note(Letter::F, kNatural)) == Interval(5, kFlat));
    CHECK(intervalBetween(Note(Letter::F, kNatural), Note(Letter::B, kNatural)) == Interval(4, kSharp));
    CHECK(intervalBetween(Note(Letter::G, kNatural), Note(Letter::F, kNatural)) == Interval(7, kFlat));
    CHECK(intervalBetween(Note(Letter::D, kNatural), Note(Letter::D, kNatural)) == Interval(1));
}

TEST_CASE("intervals sort by number then by alteration", "[interval]")
{
    std::vector<Interval> formula{Interval(9), Interval(5, kSharp), Interval(1), Interval(5, kFlat),
                                  Interval(3)};
    std::ranges::sort(formula);
    CHECK(formula == std::vector<Interval>{Interval(1), Interval(3), Interval(5, kFlat), Interval(5, kSharp),
                                           Interval(9)});
}

TEST_CASE("each semitone distance has one canonical interval that can be respelled", "[interval]")
{
    for (int semitones = 0; semitones < kSemitonesPerOctave; ++semitones)
    {
        CHECK(intervalForSemitones(semitones).semitones() == semitones);
    }
    CHECK(intervalForSemitones(3) == Interval(3, kFlat));
    CHECK(intervalForSemitones(6) == Interval(4, kSharp));
    CHECK(intervalForSemitones(13) == Interval(2, kFlat));

    CHECK(enharmonic(Interval(3, kFlat), -1) == Interval(2, kSharp));
    CHECK(enharmonic(Interval(4, kSharp), 1) == Interval(5, kFlat));
    CHECK(enharmonic(Interval(10), 1) == Interval(11, kFlat));
}
