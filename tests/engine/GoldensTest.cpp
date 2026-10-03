// SPDX-License-Identifier: GPL-3.0-or-later
#include "TestHelpers.h"
#include "engine/theory/ChordParser.h"
#include "engine/theory/Roman.h"

#include <catch2/catch_test_macros.hpp>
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
        CHECK(chord.pitchClasses().pitchClasses() == entry["pitchClasses"].get<std::vector<int>>());
        CHECK(chord.bassPitchClass() == entry["bass"].get<int>());
    }
}

TEST_CASE("roman numerals agree with music21's analysis", "[golden]")
{
    const auto golden = fixture("roman_numerals.json");
    const auto& entries = golden["entries"];
    REQUIRE(!entries.empty());
    for (const auto& entry : entries)
    {
        const bool major = entry["mode"] == "major";
        INFO(entry["key"].get<std::string>()
             << " " << entry["mode"].get<std::string>() << ": " << entry["figure"].get<std::string>());

        const Scale key(noteOf(entry["key"]), *shippedCatalogue().scale(major ? "major" : "aeolian"));
        const Note root = noteOf(entry["root"]);
        std::vector<Interval> formula;
        for (const auto& note : entry["notes"])
        {
            formula.push_back(intervalBetween(root, noteOf(note)));
        }
        const Chord chord(root, formula, noteOf(entry["bass"]));

        DisplayOptions options;
        options.numeralReference = major ? NumeralReference::MajorOfTonic : NumeralReference::CurrentScale;
        const auto numeral = romanNumeral(chord, key, shippedCatalogue(), options);

        CHECK(numeral.degree == entry["degree"].get<int>());
        CHECK(numeral.inversion == entry["inversion"].get<int>());
        CHECK(numeral.upperCase == entry["upperCase"].get<bool>());
        if (major)
        {
            CHECK(numeral.alteration == entry["alteration"].get<int>());
        }
    }
}
