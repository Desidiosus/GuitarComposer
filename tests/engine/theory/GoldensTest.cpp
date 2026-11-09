// SPDX-License-Identifier: GPL-3.0-or-later
#include "TestHelpers.h"
#include "engine/theory/chords/ChordParser.h"
#include "engine/theory/harmony/Roman.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <fstream>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

using namespace guitarcomposer::theory;
using namespace testdata;
using Json = nlohmann::json;

namespace
{

Json fixture(const std::string& name)
{
    std::ifstream stream(std::string(GUITARCOMPOSER_FIXTURES_DIR) + "/" + name);
    REQUIRE(stream.good());
    return Json::parse(stream);
}

Note noteOf(const Json& value)
{
    return parseNote(value.get<std::string>()).value();
}

bool isMajor(const Json& entry)
{
    return entry["mode"] == "major";
}

std::string goldenLabel(const Json& entry)
{
    return entry["key"].get<std::string>() + " " + entry["mode"].get<std::string>() + ": " +
           entry["figure"].get<std::string>();
}

Scale goldenKey(const Json& entry)
{
    return {noteOf(entry["key"]), *shippedCatalogue().scale(isMajor(entry) ? "major" : "aeolian")};
}

Chord goldenChord(const Json& entry)
{
    const Note root = noteOf(entry["root"]);
    std::vector<Interval> formula;
    for (const auto& note : entry["notes"])
    {
        formula.push_back(intervalBetween(root, noteOf(note)));
    }
    return {root, formula, noteOf(entry["bass"])};
}

} // namespace

TEST_CASE("chord symbols parse to the notes music21 gives them", "[golden]")
{
    const auto golden = fixture("chord_symbols.json");
    const auto& entries = golden["entries"];
    REQUIRE(!entries.empty());
    for (const auto& entry : entries)
    {
        const auto symbol = entry["symbol"].get<std::string>();
        INFO(symbol);
        const auto parsed = parseChord(symbol);
        REQUIRE(parsed.has_value());
        const auto& chord = std::get<Chord>(*parsed);
        CHECK(chord.pitchClasses().pitchClasses() == entry["pitchClasses"].get<std::vector<std::int32_t>>());
        CHECK(chord.bassPitchClass() == entry["bass"].get<std::int32_t>());
    }
}

TEST_CASE("roman numerals agree with music21's analysis", "[golden]")
{
    const auto golden = fixture("roman_numerals.json");
    const auto& entries = golden["entries"];
    REQUIRE(!entries.empty());
    for (const auto& entry : entries)
    {
        const bool major = isMajor(entry);
        INFO(goldenLabel(entry));

        const Scale key = goldenKey(entry);
        const Chord chord = goldenChord(entry);

        const DisplayOptions options{.numeralReference =
                                         major ? NumeralReference::MajorOfTonic : NumeralReference::CurrentScale};
        const auto numeral = romanNumeral(chord, key, shippedCatalogue(), options);

        CHECK(numeral.degree == entry["degree"].get<std::int32_t>());
        CHECK(numeral.inversion == entry["inversion"].get<std::int32_t>());
        CHECK(numeral.upperCase == entry["upperCase"].get<bool>());
        if (major)
        {
            CHECK(numeral.alteration == entry["alteration"].get<std::int32_t>());
        }
    }
}

TEST_CASE("secondary dominants agree with music21's analysis", "[golden]")
{
    const auto golden = fixture("secondary_numerals.json");
    const auto& entries = golden["entries"];
    REQUIRE(!entries.empty());
    for (const auto& entry : entries)
    {
        const auto figure = entry["figure"].get<std::string>();
        INFO(goldenLabel(entry));

        const Scale key = goldenKey(entry);
        const Chord chord = goldenChord(entry);
        const auto numeral = romanNumeral(chord, key, shippedCatalogue(), {});
        CHECK(numeral.text == figure);
        REQUIRE(numeral.secondary.has_value());
        CHECK(numeral.secondary->degree == entry["targetDegree"].get<std::int32_t>());
        CHECK(numeral.secondary->alteration == entry["targetAlteration"].get<std::int32_t>());

        constexpr DisplayOptions kMajorOfTonic{.numeralReference = NumeralReference::MajorOfTonic};
        const auto fromMajor = romanNumeral(chord, key, shippedCatalogue(), kMajorOfTonic);
        const Interval toTarget = intervalBetween(key.tonic(), noteOf(entry["targetRoot"]));
        CHECK(fromMajor.secondary == SecondaryTarget{.degree = toTarget.number(), .alteration = toTarget.alteration()});

        const auto parsed = parseRoman(figure, key, shippedCatalogue(), {});
        REQUIRE(parsed.has_value());
        CHECK(parsed->front() == chord);
    }
}

TEST_CASE("chromatic chords music21 reads as plain numerals stay plain", "[golden]")
{
    const auto golden = fixture("secondary_numerals.json");
    const auto& entries = golden["plain"];
    REQUIRE(!entries.empty());
    for (const auto& entry : entries)
    {
        INFO(goldenLabel(entry));

        const auto numeral = romanNumeral(goldenChord(entry), goldenKey(entry), shippedCatalogue(), {});
        CHECK_FALSE(numeral.secondary.has_value());
        CHECK(numeral.degree == entry["degree"].get<std::int32_t>());
    }
}
