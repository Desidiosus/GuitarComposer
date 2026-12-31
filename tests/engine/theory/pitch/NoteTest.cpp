// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/pitch/Note.h"

#include "engine/theory/Constants.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string>

using namespace guitarcomposer::theory;

TEST_CASE("notes know their pitch class including enharmonic spellings", "[note]")
{
    CHECK(Note(Letter::C, kNatural).pitchClass() == 0);
    CHECK(Note(Letter::B, kSharp).pitchClass() == 0);
    CHECK(Note(Letter::C, kFlat).pitchClass() == 11);
    CHECK(Note(Letter::E, kSharp).pitchClass() == 5);
    CHECK(Note(Letter::F, kDoubleFlat).pitchClass() == 3);
    CHECK(Note(Letter::E, kFlat) != Note(Letter::D, kSharp));
}

TEST_CASE("line-of-fifths positions round-trip", "[note]")
{
    for (std::int32_t fifths = -15; fifths <= 15; ++fifths)
    {
        CHECK(Note::fromFifths(fifths).fifths() == fifths);
    }

    CHECK(Note::fromFifths(0) == Note(Letter::C, kNatural));
    CHECK(Note::fromFifths(6) == Note(Letter::F, kSharp));
    CHECK(Note::fromFifths(-2) == Note(Letter::B, kFlat));
    CHECK(Note::fromFifths(-8) == Note(Letter::F, kFlat));
}

TEST_CASE("notes parse from ASCII and Unicode spellings", "[note]")
{
    CHECK(parseNote("C").value() == Note(Letter::C, kNatural));
    CHECK(parseNote("Eb").value() == Note(Letter::E, kFlat));
    CHECK(parseNote("F#").value() == Note(Letter::F, kSharp));
    CHECK(parseNote("Bbb").value() == Note(Letter::B, kDoubleFlat));
    CHECK(parseNote("G##").value() == Note(Letter::G, kDoubleSharp));
    CHECK(parseNote("E♭").value() == Note(Letter::E, kFlat));
    CHECK(parseNote("F♯").value() == Note(Letter::F, kSharp));
    CHECK(parseNote("B𝄫").value() == Note(Letter::B, kDoubleFlat));
    CHECK(parseNote("C𝄪").value() == Note(Letter::C, kDoubleSharp));
    CHECK(parseNote("D♮").value() == Note(Letter::D, kNatural));
}

TEST_CASE("note parse errors carry the position and token", "[note]")
{
    const auto empty = parseNote("");
    REQUIRE_FALSE(empty.has_value());
    CHECK(empty.error().position == 0);

    const auto notALetter = parseNote("H");
    REQUIRE_FALSE(notALetter.has_value());
    CHECK(notALetter.error().position == 0);
    CHECK(notALetter.error().token == "H");

    const auto trailing = parseNote("C#x");
    REQUIRE_FALSE(trailing.has_value());
    CHECK(trailing.error().position == 2);
    CHECK(trailing.error().token == "x");

    const auto tooMany = parseNote("C###");
    REQUIRE_FALSE(tooMany.has_value());
    CHECK(tooMany.error().position == 1);
}

TEST_CASE("note parse errors report whole characters as the token", "[note]")
{
    CHECK(parseNote("♯C").error().token == "♯");
    const std::string strayContinuationByte = "\x80";
    CHECK(parseNote(strayContinuationByte + "Cm").error().token == strayContinuationByte);
    const std::string truncatedSharpLead = "\xE2";
    CHECK(parseNote(truncatedSharpLead + "C").error().token == truncatedSharpLead);
}

TEST_CASE("note prefixes report how much text they consumed", "[note]")
{
    const auto prefix = helpers::parseNotePrefix("Bbm7");
    REQUIRE(prefix.has_value());
    CHECK(prefix->note == Note(Letter::B, kFlat));
    CHECK(prefix->length == 2);
    CHECK_FALSE(helpers::parseNotePrefix("m7").has_value());
}

TEST_CASE("notes format with ASCII or Unicode accidentals", "[note]")
{
    CHECK(formatNote(Note(Letter::E, kFlat)) == "Eb");
    CHECK(formatNote(Note(Letter::F, kSharp)) == "F#");
    CHECK(formatNote(Note(Letter::B, kDoubleFlat)) == "Bbb");
    CHECK(formatNote(Note(Letter::E, kFlat), Accidentals::Unicode) == "E♭");
    CHECK(formatNote(Note(Letter::F, kSharp), Accidentals::Unicode) == "F♯");
    CHECK(formatNote(Note(Letter::C, kDoubleSharp), Accidentals::Unicode) == "C𝄪");
    CHECK(formatNote(Note(Letter::B, kDoubleFlat), Accidentals::Unicode) == "B𝄫");
}

TEST_CASE("note sets parse from space-separated names", "[note]")
{
    CHECK(parseNoteSet("C  E G E").value() == PitchClassSet::of({0, 4, 7}));
    CHECK(parseNoteSet("").value().empty());

    const auto bad = parseNoteSet("C Eq G");
    REQUIRE_FALSE(bad.has_value());
    CHECK(bad.error().position == 3);
    CHECK(bad.error().token == "q");
}
