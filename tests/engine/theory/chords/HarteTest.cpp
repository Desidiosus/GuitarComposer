// SPDX-License-Identifier: GPL-3.0-or-later
#include "TestHelpers.h"
#include "engine/theory/Constants.h"
#include "engine/theory/chords/ChordParser.h"

#include <catch2/catch_test_macros.hpp>
#include <string>
#include <vector>

using namespace guitarcomposer::theory;
using namespace testdata;

TEST_CASE("Harte shorthands parse", "[harte]")
{
    CHECK(formulaOf("C:maj") == Tokens{"1", "3", "5"});
    CHECK(formulaOf("C:min7") == Tokens{"1", "b3", "5", "b7"});
    CHECK(formulaOf("C:hdim7") == Tokens{"1", "b3", "b5", "b7"});
    CHECK(formulaOf("C:minmaj7") == Tokens{"1", "b3", "5", "7"});
    CHECK(formulaOf("C:13") == Tokens{"1", "3", "5", "b7", "9", "11", "13"});
    CHECK(formulaOf("C:5") == Tokens{"1", "5"});
    CHECK(chordOf("Bb:hdim7").root() == Note(Letter::B, kFlat));
}

TEST_CASE("Harte degree lists add and omit degrees", "[harte]")
{
    CHECK(formulaOf("C:(1,b3,5)") == Tokens{"1", "b3", "5"});
    CHECK(formulaOf("C:(3,5,b7)") == Tokens{"1", "3", "5", "b7"});
    CHECK(formulaOf("C:min7(*5)") == Tokens{"1", "b3", "b7"});
    CHECK(formulaOf("C:7(b9)") == Tokens{"1", "3", "5", "b7", "b9"});
    CHECK(formulaOf("C:maj(9)") == Tokens{"1", "3", "5", "9"});
}

TEST_CASE("Harte basses are degrees above the root", "[harte]")
{
    CHECK(*chordOf("C:maj7/3").bass() == Note(Letter::E, kNatural));
    CHECK(*chordOf("A:min/b3").bass() == Note(Letter::C, kNatural));
    CHECK(*chordOf("D:7/b7").bass() == Note(Letter::C, kNatural));
}

TEST_CASE("no-chord symbols parse", "[harte]")
{
    for (const auto* text : {"N", "NC", "N.C.", "N.C"})
    {
        const auto parsed = parseChord(text);
        REQUIRE(parsed.has_value());
        CHECK(std::holds_alternative<NoChord>(*parsed));
    }
}

TEST_CASE("Harte errors point at the problem", "[harte]")
{
    CHECK(errorOf("C:").position == 2);

    const auto unknown = errorOf("C:foo");
    CHECK(unknown.position == 2);
    CHECK(unknown.token == "foo");

    CHECK(errorOf("C:(1,x)").position == 5);
    CHECK(errorOf("C:min7(*5").position == 9);
    CHECK(errorOf("C:maj/x").position == 6);
    CHECK(errorOf("C:maj/3x").position == 6);
    CHECK(errorOf("C:(1,3,2000000000)").position == 7);
    CHECK(errorOf("C:(1,3,99)").position == 7);
}
