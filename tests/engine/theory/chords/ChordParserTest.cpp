// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/chords/ChordParser.h"

#include "TestHelpers.h"
#include "engine/theory/Constants.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string>
#include <vector>

using namespace guitarcomposer::theory;
using namespace testdata;

TEST_CASE("roots keep their spelling", "[parser]")
{
    CHECK(chordOf("C").root() == Note(Letter::C, kNatural));
    CHECK(chordOf("Bbm7").root() == Note(Letter::B, kFlat));
    CHECK(chordOf("F#7").root() == Note(Letter::F, kSharp));
    CHECK(chordOf("E♭maj7").root() == Note(Letter::E, kFlat));
    CHECK(chordOf("Cb5").root() == Note(Letter::C, kFlat));
    CHECK(formulaOf("Cb5") == Tokens{"1", "5"});
}

TEST_CASE("pop and rock symbols parse to formulas", "[parser]")
{
    CHECK(formulaOf("C") == Tokens{"1", "3", "5"});
    CHECK(formulaOf("Cm") == Tokens{"1", "b3", "5"});
    CHECK(formulaOf("C7") == Tokens{"1", "3", "5", "b7"});
    CHECK(formulaOf("Cmaj7") == Tokens{"1", "3", "5", "7"});
    CHECK(formulaOf("CM7") == Tokens{"1", "3", "5", "7"});
    CHECK(formulaOf("Cm7") == Tokens{"1", "b3", "5", "b7"});
    CHECK(formulaOf("Cm7b5") == Tokens{"1", "b3", "b5", "b7"});
    CHECK(formulaOf("Cm7-5") == Tokens{"1", "b3", "b5", "b7"});
    CHECK(formulaOf("Csus2") == Tokens{"1", "2", "5"});
    CHECK(formulaOf("Csus4") == Tokens{"1", "4", "5"});
    CHECK(formulaOf("Csus") == Tokens{"1", "4", "5"});
    CHECK(formulaOf("C7sus4") == Tokens{"1", "4", "5", "b7"});
    CHECK(formulaOf("Csus2sus4") == Tokens{"1", "2", "4", "5"});
    CHECK(formulaOf("Cadd9") == Tokens{"1", "3", "5", "9"});
    CHECK(formulaOf("Cmadd9") == Tokens{"1", "b3", "5", "9"});
    CHECK(formulaOf("Cadd2") == Tokens{"1", "2", "3", "5"});
    CHECK(formulaOf("C6") == Tokens{"1", "3", "5", "6"});
    CHECK(formulaOf("Cm6") == Tokens{"1", "b3", "5", "6"});
    CHECK(formulaOf("C6/9") == Tokens{"1", "3", "5", "6", "9"});
    CHECK(formulaOf("C69") == Tokens{"1", "3", "5", "6", "9"});
    CHECK(formulaOf("C5") == Tokens{"1", "5"});
    CHECK(formulaOf("Cdim") == Tokens{"1", "b3", "b5"});
    CHECK(formulaOf("Cdim7") == Tokens{"1", "b3", "b5", "bb7"});
    CHECK(formulaOf("Caug") == Tokens{"1", "3", "#5"});
    CHECK(formulaOf("Caug7") == Tokens{"1", "3", "#5", "b7"});
    CHECK(formulaOf("C(b5)") == Tokens{"1", "3", "b5"});
    CHECK(formulaOf("Cno5") == Tokens{"1", "3"});
    CHECK(formulaOf("C7no3") == Tokens{"1", "5", "b7"});
    CHECK(formulaOf("Cmadd9no5") == Tokens{"1", "b3", "9"});
}

TEST_CASE("extensions imply the lower stack", "[parser]")
{
    CHECK(formulaOf("C9") == Tokens{"1", "3", "5", "b7", "9"});
    CHECK(formulaOf("Cmaj(7)") == Tokens{"1", "3", "5", "7"});
    CHECK(formulaOf("Cmaj 7") == Tokens{"1", "3", "5", "7"});
    CHECK(formulaOf("CM 7") == Tokens{"1", "3", "5", "7"});
    CHECK(formulaOf("CM(9)") == Tokens{"1", "3", "5", "7", "9"});
    CHECK(formulaOf("Cmaj9") == Tokens{"1", "3", "5", "7", "9"});
    CHECK(formulaOf("Cm11") == Tokens{"1", "b3", "5", "b7", "9", "11"});
    CHECK(formulaOf("C11") == Tokens{"1", "3", "5", "b7", "9", "11"});
    CHECK(formulaOf("C13") == Tokens{"1", "3", "5", "b7", "9", "13"});
    CHECK(formulaOf("Cmaj13") == Tokens{"1", "3", "5", "7", "9", "13"});
    CHECK(formulaOf("Cm13") == Tokens{"1", "b3", "5", "b7", "9", "11", "13"});
    CHECK(formulaOf("C9sus4") == Tokens{"1", "4", "5", "b7", "9"});
    CHECK(formulaOf("Cdim9") == Tokens{"1", "b3", "b5", "bb7", "9"});
}

TEST_CASE("a major marker applies only to the number right after it", "[parser]")
{
    CHECK(formulaOf("CM b9 7") == Tokens{"1", "3", "5", "b7", "b9"});
    CHECK(formulaOf("Cmaj (b9) 7") == Tokens{"1", "3", "5", "b7", "b9"});
    CHECK(formulaOf("CΔ 9") == Tokens{"1", "3", "5", "7", "9"});

    const auto repeated = errorOf("Cmaj maj7");
    CHECK(repeated.message == "duplicate major marker");
    CHECK(repeated.position == 5);
    CHECK(errorOf("Cmaj6 maj").message == "duplicate major marker");
    CHECK(errorOf("Cmaj 6 maj").message == "duplicate major marker");
}

TEST_CASE("alterations replace or add degrees", "[parser]")
{
    CHECK(formulaOf("C7b9") == Tokens{"1", "3", "5", "b7", "b9"});
    CHECK(formulaOf("C7#9") == Tokens{"1", "3", "5", "b7", "#9"});
    CHECK(formulaOf("C7b5") == Tokens{"1", "3", "b5", "b7"});
    CHECK(formulaOf("C7#5") == Tokens{"1", "3", "#5", "b7"});
    CHECK(formulaOf("C7b5#5") == Tokens{"1", "3", "b5", "#5", "b7"});
    CHECK(formulaOf("C9#11") == Tokens{"1", "3", "5", "b7", "9", "#11"});
    CHECK(formulaOf("C13b9") == Tokens{"1", "3", "5", "b7", "b9", "13"});
    CHECK(formulaOf("C7(b9,#11)") == Tokens{"1", "3", "5", "b7", "b9", "#11"});
    CHECK(formulaOf("C7#9b13") == Tokens{"1", "3", "5", "b7", "#9", "b13"});
    CHECK(formulaOf("C7alt") == Tokens{"1", "3", "b7", "b9", "#9", "b13"});
    CHECK(formulaOf("C7alt(no3)") == Tokens{"1", "b7", "b9", "#9", "b13"});
    CHECK(formulaOf("C7alt(add11)") == Tokens{"1", "3", "b7", "b9", "#9", "11", "b13"});
    CHECK(formulaOf("Caddb9") == Tokens{"1", "3", "5", "b9"});
    CHECK(formulaOf("Cdim#5") == Tokens{"1", "b3", "b5", "#5"});
}

TEST_CASE("jazz shorthand and Unicode symbols parse", "[parser]")
{
    CHECK(formulaOf("C-7") == Tokens{"1", "b3", "5", "b7"});
    CHECK(formulaOf("C-") == Tokens{"1", "b3", "5"});
    CHECK(formulaOf("CΔ7") == Tokens{"1", "3", "5", "7"});
    CHECK(formulaOf("CΔ") == Tokens{"1", "3", "5", "7"});
    CHECK(formulaOf("C^7") == Tokens{"1", "3", "5", "7"});
    CHECK(formulaOf("C△9") == Tokens{"1", "3", "5", "7", "9"});
    CHECK(formulaOf("Cø") == Tokens{"1", "b3", "b5", "b7"});
    CHECK(formulaOf("Cø7") == Tokens{"1", "b3", "b5", "b7"});
    CHECK(formulaOf("Cø9") == Tokens{"1", "b3", "b5", "b7", "9"});
    CHECK(formulaOf("C°7") == Tokens{"1", "b3", "b5", "bb7"});
    CHECK(formulaOf("Co7") == Tokens{"1", "b3", "b5", "bb7"});
    CHECK(formulaOf("C+") == Tokens{"1", "3", "#5"});
    CHECK(formulaOf("C+7") == Tokens{"1", "3", "#5", "b7"});
    CHECK(formulaOf("Cmi7") == Tokens{"1", "b3", "5", "b7"});
    CHECK(formulaOf("Cma7") == Tokens{"1", "3", "5", "7"});
    CHECK(formulaOf("Cmin(maj7)") == Tokens{"1", "b3", "5", "7"});
    CHECK(formulaOf("CmM7") == Tokens{"1", "b3", "5", "7"});
    CHECK(formulaOf("C-Δ7") == Tokens{"1", "b3", "5", "7"});
    CHECK(formulaOf("Cdim(maj7)") == Tokens{"1", "b3", "b5", "7"});
    CHECK(formulaOf("C7♭9♯11") == Tokens{"1", "3", "5", "b7", "b9", "#11"});
    CHECK(formulaOf("C7+5") == Tokens{"1", "3", "#5", "b7"});
}

TEST_CASE("slash basses are spelled notes", "[parser]")
{
    const auto chord = chordOf("C/E");
    REQUIRE(chord.bass().has_value());
    CHECK(*chord.bass() == Note(Letter::E, kNatural));

    CHECK(*chordOf("Am7/G").bass() == Note(Letter::G, kNatural));
    CHECK(*chordOf("C6/9/E").bass() == Note(Letter::E, kNatural));
    CHECK(*chordOf("D/F♯").bass() == Note(Letter::F, kSharp));
}

TEST_CASE("parse errors point at the offending token", "[parser]")
{
    CHECK(errorOf("").position == 0);
    CHECK(errorOf("H7").token == "H");

    const auto unknown = errorOf("Cx");
    CHECK(unknown.position == 1);
    CHECK(unknown.token == "x");

    const auto duplicate = errorOf("C7b9b9");
    CHECK(duplicate.position == 4);
    CHECK(duplicate.token == "b9");

    const auto conflict = errorOf("Cmdim");
    CHECK(conflict.position == 2);
    CHECK(conflict.token == "dim");

    CHECK(errorOf("C7b2").token == "b2");
    CHECK(errorOf("C79").token == "79");
    CHECK(errorOf("C7/").position == 3);
    CHECK(errorOf("C7/H").token == "H");
    CHECK(errorOf("C9alt").message.find("alt") != std::string::npos);
    CHECK(errorOf("C5maj7").position == 1);
}

TEST_CASE("unknown chord tokens report whole characters", "[parser]")
{
    CHECK(errorOf("C♥7").token == "♥");
    const std::string strayContinuationByte = "\x80";
    CHECK(errorOf("C" + strayContinuationByte + "7").token == strayContinuationByte);
}

TEST_CASE("roots and basses take at most a double sharp or flat", "[parser]")
{
    const auto root = errorOf("C###");
    CHECK(root.message == "too many accidentals");
    CHECK(root.position == 1);
    CHECK(errorOf("Cbbb:maj").message == "too many accidentals");

    const auto bass = errorOf("C/E###");
    CHECK(bass.message == "too many accidentals");
    CHECK(bass.position == 3);

    CHECK(formulaOf("C##") == Tokens{"1", "3", "5"});
}

TEST_CASE("the parser never crashes on arbitrary input", "[parser]")
{
    const std::string alphabet = "ABCDEFGabcdefgmijMnosu#b+-^()/,0123456789 :*";
    std::uint32_t state = 12345;
    for (std::int32_t round = 0; round < 5000; ++round)
    {
        std::string text;
        state = state * 1664525u + 1013904223u;
        const auto length = 1 + state % 10;
        for (std::uint32_t i = 0; i < length; ++i)
        {
            state = state * 1664525u + 1013904223u;
            text += alphabet[state % alphabet.size()];
        }
        if (const auto result = parseChord(text); !result)
        {
            CHECK(result.error().position <= text.size());
        }
    }
}

TEST_CASE("a chord sequence reads every space-separated symbol", "[parser]")
{
    CHECK(parseChordSequence("  G  Em7 C/E D ").value() ==
          std::vector{chordOf("G"), chordOf("Em7"), chordOf("C/E"), chordOf("D")});
    CHECK(parseChordSequence("").value().empty());
}

TEST_CASE("a chord sequence names the first symbol it cannot play", "[parser]")
{
    const auto unreadable = parseChordSequence("G Hm7 Xb").error();
    CHECK(unreadable.token == "Hm7");
    CHECK(unreadable.position == 2);
    CHECK(parseChordSequence("G N.C. D").error().token == "N.C.");
}
