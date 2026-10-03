// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/Pitch.h"

#include "engine/theory/Constants.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::theory;

TEST_CASE("pitches convert to MIDI with the octave belonging to the letter", "[pitch]")
{
    CHECK(Pitch(Note(Letter::C, kNatural), 4).midi() == 60);
    CHECK(Pitch(Note(Letter::C, kFlat), 4).midi() == 59);
    CHECK(Pitch(Note(Letter::B, kSharp), 3).midi() == 60);
    CHECK(Pitch(Note(Letter::A, kNatural), 0).midi() == 21);
}

TEST_CASE("MIDI numbers convert to pitches with a given spelling", "[pitch]")
{
    CHECK(Pitch::fromMidi(61, Note(Letter::D, kFlat)) == Pitch(Note(Letter::D, kFlat), 4));
    CHECK(Pitch::fromMidi(60, Note(Letter::B, kSharp)) == Pitch(Note(Letter::B, kSharp), 3));
    CHECK(Pitch::fromMidi(59, Note(Letter::C, kFlat)) == Pitch(Note(Letter::C, kFlat), 4));
}

TEST_CASE("pitch text uses the selected octave convention", "[pitch]")
{
    CHECK(parsePitch("C4").value().midi() == 60);
    CHECK(parsePitch("C3", OctaveConvention::MiddleC3).value().midi() == 60);
    CHECK(parsePitch("Eb-1").value().midi() == 3);
    CHECK(parsePitch("F#2").value().midi() == 42);

    CHECK(formatPitch(Pitch(Note(Letter::C, kNatural), 4)) == "C4");
    CHECK(formatPitch(Pitch(Note(Letter::C, kNatural), 4), Accidentals::Ascii, OctaveConvention::MiddleC3) ==
          "C3");
    CHECK(formatPitch(Pitch(Note(Letter::E, kFlat), 4), Accidentals::Unicode) == "E♭4");
}

TEST_CASE("pitch parse errors point at the problem", "[pitch]")
{
    const auto missingOctave = parsePitch("C");
    REQUIRE_FALSE(missingOctave.has_value());
    CHECK(missingOctave.error().position == 1);

    const auto trailing = parsePitch("C4x");
    REQUIRE_FALSE(trailing.has_value());
    CHECK(trailing.error().position == 2);
    CHECK(trailing.error().token == "x");

    CHECK_FALSE(parsePitch("C99").has_value());

    const auto accidentals = parsePitch("C###4");
    REQUIRE_FALSE(accidentals.has_value());
    CHECK(accidentals.error().message == "too many accidentals");
}

TEST_CASE("pitch parsing rejects huge octaves to prevent overflow", "[pitch]")
{
    CHECK_FALSE(parsePitch("C2147483647").has_value());
    CHECK_FALSE(parsePitch("C1073741823").has_value());

    CHECK(parsePitch("C-1").value().midi() == kLowestMidiNote);
    CHECK(parsePitch("G9").value().midi() == kHighestMidiNote);
    CHECK_FALSE(parsePitch("G#9").has_value());
}
