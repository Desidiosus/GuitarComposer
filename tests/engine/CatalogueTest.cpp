// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/Catalogue.h"

#include "TestCatalogueJson.h"

#include <catch2/catch_test_macros.hpp>
#include <cctype>
#include <cstdint>
#include <nlohmann/json.hpp>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace guitarcomposer::theory;
using guitarcomposer::data::LoadError;

namespace
{

std::string chordsWith(const std::string& qualities)
{
    return R"({"format": "guitarcomposer.chords", "version": 1, "qualities": [)" + qualities + "]}";
}

constexpr std::string_view kNoScales = R"({"format": "guitarcomposer.scales", "version": 1, "scales": []})";
constexpr std::string_view kNoChords =
    R"({"format": "guitarcomposer.chords", "version": 1, "qualities": []})";

LoadError chordError(const std::string& qualities)
{
    const auto result = Catalogue::fromJson(chordsWith(qualities), kNoScales);
    REQUIRE_FALSE(result.has_value());
    return result.error();
}

std::string loaderPath(const std::string& pointer)
{
    std::string path;
    std::istringstream parts(pointer.substr(1));
    for (std::string part; std::getline(parts, part, '/');)
    {
        path += std::isdigit(static_cast<unsigned char>(part.front())) != 0
                    ? "[" + part + "]"
                    : (path.empty() ? "" : ".") + part;
    }
    return path;
}

const std::string kValidQuality =
    R"({"id": "maj", "formula": ["1","3","5"], "symbol": {"pop": "", "long": "major"}, "complexity": 1})";

} // namespace

TEST_CASE("qualities load with formulas and masks and symbols", "[catalogue]")
{
    const auto catalogue = testdata::catalogue();
    const auto* minorSeventh = catalogue.quality("m7");
    REQUIRE(minorSeventh != nullptr);

    CHECK(minorSeventh->formula ==
          std::vector<Interval>{kPerfectUnison, kMinorThird, kPerfectFifth, kMinorSeventh});
    CHECK(minorSeventh->mask == PitchClassSet::of({0, 3, 7, 10}));
    CHECK(minorSeventh->requiredMask == PitchClassSet::of({0, 3, 10}));
    CHECK(minorSeventh->minor);
    CHECK(minorSeventh->symbol(SymbolStyle::Pop) == "m7");
    CHECK(minorSeventh->symbol(SymbolStyle::Jazz) == "-7");
    CHECK(minorSeventh->symbol(SymbolStyle::Long) == "minor seventh");
    CHECK(catalogue.quality("7")->symbol(SymbolStyle::Jazz) == "7");
    CHECK(catalogue.quality("nonexistent") == nullptr);
}

TEST_CASE("qualities are found by their root-relative mask", "[catalogue]")
{
    const auto catalogue = testdata::catalogue();
    const auto matches = catalogue.qualitiesWithMask(PitchClassSet::of({0, 3, 7, 10}));
    REQUIRE(matches.size() == 1);
    CHECK(matches.front()->id == "m7");
    CHECK(catalogue.qualitiesWithMask(PitchClassSet::of({0, 1, 2})).empty());
}

TEST_CASE("the best quality for a mask is the first of all qualities with that mask", "[catalogue]")
{
    const auto ties = Catalogue::fromJson(chordsWith(R"(
        {"id": "a", "formula": ["1","3","5"], "symbol": {"pop": "a", "long": "a"}, "complexity": 3},
        {"id": "b", "formula": ["1","3","5"], "symbol": {"pop": "b", "long": "b"}, "complexity": 2},
        {"id": "c", "formula": ["1","3","5"], "symbol": {"pop": "c", "long": "c"}, "complexity": 2},
        {"id": "d", "formula": ["1","3","5"], "symbol": {"pop": "d", "long": "d"}, "complexity": 3, "preferred": true},
        {"id": "e", "formula": ["1","b3","5"], "symbol": {"pop": "e", "long": "e"}, "complexity": 2},
        {"id": "f", "formula": ["1","b3","5"], "symbol": {"pop": "f", "long": "f"}, "complexity": 2})"),
                                          kNoScales)
                          .value();
    CHECK(ties.bestQualityWithMask(PitchClassSet::of({0, 4, 7}))->id == "d");
    CHECK(ties.bestQualityWithMask(PitchClassSet::of({0, 3, 7}))->id == "e");

    for (const auto* catalogue : {&ties, &testdata::testCatalogue()})
    {
        for (std::uint16_t bits = 0; bits < kPitchClassSetCount; ++bits)
        {
            const auto mask = PitchClassSet::fromMask(bits);
            const auto all = catalogue->qualitiesWithMask(mask);
            INFO("mask " << bits);
            CHECK(catalogue->bestQualityWithMask(mask) == (all.empty() ? nullptr : all.front()));
        }
    }
}

TEST_CASE("scales are found by id or name or alias ignoring case", "[catalogue]")
{
    const auto catalogue = testdata::catalogue();
    REQUIRE(catalogue.scale("Natural minor") != nullptr);
    CHECK(catalogue.scale("Natural minor")->id == "aeolian");
    CHECK(catalogue.scale("DORIAN")->id == "dorian");
    CHECK(catalogue.scale("ionian")->id == "major");
    CHECK(catalogue.scale("no such scale") == nullptr);
    CHECK(catalogue.scale("major-pentatonic")->mask == PitchClassSet::of({0, 2, 4, 7, 9}));
}

TEST_CASE("scale families and mood tags are listed once in catalogue order", "[catalogue]")
{
    const auto catalogue = testdata::catalogue();
    CHECK(catalogue.scaleFamilies() ==
          std::vector<std::string>{"major", "harmonic-minor", "melodic-minor", "pentatonic", "blues"});
    CHECK(catalogue.moodTags() == std::vector<std::string>{"dark", "exotic", "bright", "dreamy"});
}

TEST_CASE("brightness orders the diatonic modes from Lydian to Locrian", "[catalogue]")
{
    const auto catalogue = testdata::catalogue();
    CHECK(catalogue.scale("lydian")->brightness == 1.0);
    CHECK(catalogue.scale("locrian")->brightness == -1.0);

    const std::vector<std::string> brightToDark{"lydian",  "major",    "mixolydian", "dorian",
                                                "aeolian", "phrygian", "locrian"};
    for (std::size_t i = 1; i < brightToDark.size(); ++i)
    {
        CHECK(catalogue.scale(brightToDark[i - 1])->brightness >
              catalogue.scale(brightToDark[i])->brightness);
    }
}

TEST_CASE("load errors name the document and the JSON path", "[catalogue]")
{
    const auto invalidJson = Catalogue::fromJson("{not json", kNoScales);
    REQUIRE_FALSE(invalidJson.has_value());
    CHECK(invalidJson.error().document == "chords");
    CHECK(invalidJson.error().path == "$");

    const auto overflowingNumber =
        Catalogue::fromJson(R"({"format": "guitarcomposer.chords", "version": 1e400})", kNoScales);
    REQUIRE_FALSE(overflowingNumber.has_value());
    CHECK(overflowingNumber.error().path == "$");

    const auto wrongFormat = Catalogue::fromJson(R"({"format": "other", "version": 1})", kNoScales);
    REQUIRE_FALSE(wrongFormat.has_value());
    CHECK(wrongFormat.error().path == "format");

    const auto newerVersion =
        Catalogue::fromJson(R"({"format": "guitarcomposer.chords", "version": 2})", kNoScales);
    REQUIRE_FALSE(newerVersion.has_value());
    CHECK(newerVersion.error().path == "version");

    CHECK(chordError(kValidQuality + "," + kValidQuality).path == "qualities[1].id");
    CHECK(chordError(
              R"({"id": "x", "formula": ["1","x3"], "symbol": {"pop": "x", "long": "x"}, "complexity": 1})")
              .path == "qualities[0].formula[1]");
    CHECK(chordError(
              R"({"id": "x", "formula": ["3","5"], "symbol": {"pop": "x", "long": "x"}, "complexity": 1})")
              .path == "qualities[0].formula");
    CHECK(
        chordError(
            R"({"id": "x", "formula": ["1","3"], "optional": ["5"], "symbol": {"pop": "x", "long": "x"}, "complexity": 1})")
            .path == "qualities[0].optional[0]");
    CHECK(chordError(
              R"({"id": "x", "formula": ["1","3"], "symbol": {"pop": "x", "long": "x"}, "complexity": 11})")
              .path == "qualities[0].complexity");
    CHECK(chordError(R"({"id": "x", "formula": ["1","3"], "symbol": {"long": "x"}, "complexity": 1})").path ==
          "qualities[0].symbol.pop");

    const auto badScale = Catalogue::fromJson(
        kNoChords,
        R"({"format": "guitarcomposer.scales", "version": 1, "scales": [{"id": "x", "formula": ["1"]}]})");
    REQUIRE_FALSE(badScale.has_value());
    CHECK(badScale.error().document == "scales");
    CHECK(badScale.error().path == "scales[0].name");
}

TEST_CASE("a scale type without a commonness rank does not load", "[catalogue]")
{
    const auto unranked = Catalogue::fromJson(
        kNoChords,
        R"({"format": "guitarcomposer.scales", "version": 1, "scales": [{"id": "x", "name": "X", "formula": ["1"]}]})");
    REQUIRE_FALSE(unranked.has_value());
    CHECK(unranked.error().path == "scales[0].commonness");
}

TEST_CASE("unknown keys are ignored", "[catalogue]")
{
    const auto result = Catalogue::fromJson(
        chordsWith(
            R"({"id": "maj", "formula": ["1","3","5"], "symbol": {"pop": "", "long": "major"}, "complexity": 1, "future": 7})"),
        kNoScales);
    CHECK(result.has_value());
}

TEST_CASE("loading from a missing directory reports the file", "[catalogue]")
{
    const auto result = Catalogue::fromDirectory("/nonexistent/guitarcomposer");
    REQUIRE_FALSE(result.has_value());
    CHECK(result.error().document.ends_with("chords.json"));
}

TEST_CASE("malformed optional fields return LoadError instead of throwing", "[catalogue]")
{
    const auto badMinor = Catalogue::fromJson(
        chordsWith(
            R"({"id": "x", "formula": ["1","3"], "symbol": {"pop": "x", "long": "x"}, "complexity": 1, "minor": "yes"})"),
        kNoScales);
    REQUIRE_FALSE(badMinor.has_value());
    CHECK(badMinor.error().path == "qualities[0].minor");

    const auto badPreferred = Catalogue::fromJson(
        chordsWith(
            R"({"id": "x", "formula": ["1","3"], "symbol": {"pop": "x", "long": "x"}, "complexity": 1, "preferred": 123})"),
        kNoScales);
    REQUIRE_FALSE(badPreferred.has_value());
    CHECK(badPreferred.error().path == "qualities[0].preferred");

    const auto badMode = Catalogue::fromJson(
        kNoChords,
        R"({"format": "guitarcomposer.scales", "version": 1, "scales": [{"id": "x", "name": "X", "formula": ["1"], "mode": "two"}]})");
    REQUIRE_FALSE(badMode.has_value());
    CHECK(badMode.error().path == "scales[0].mode");

    const auto badFamily = Catalogue::fromJson(
        kNoChords,
        R"({"format": "guitarcomposer.scales", "version": 1, "scales": [{"id": "x", "name": "X", "formula": ["1"], "family": 42}]})");
    REQUIRE_FALSE(badFamily.has_value());
    CHECK(badFamily.error().path == "scales[0].family");

    const auto badDescription = Catalogue::fromJson(
        kNoChords,
        R"({"format": "guitarcomposer.scales", "version": 1, "scales": [{"id": "x", "name": "X", "formula": ["1"], "description": []}]})");
    REQUIRE_FALSE(badDescription.has_value());
    CHECK(badDescription.error().path == "scales[0].description");
}

TEST_CASE("a field of the wrong type is reported at its path", "[catalogue]")
{
    using Json = nlohmann::json;
    const auto tooBig = Json(std::int64_t{1} << 32 | 1);

    const Json chords = {{"format", "guitarcomposer.chords"},
                         {"version", 1},
                         {"qualities",
                          {{{"id", "7"},
                            {"formula", {"1", "3", "5", "b7"}},
                            {"optional", {"5"}},
                            {"symbol", {{"pop", "7"}, {"jazz", "7"}, {"long", "dominant seventh"}}},
                            {"aliases", {"dom7"}},
                            {"complexity", 2},
                            {"minor", false},
                            {"preferred", true}}}}};
    const Json scales = {{"format", "guitarcomposer.scales"},
                         {"version", 1},
                         {"scales",
                          {{{"id", "major"},
                            {"name", "Major"},
                            {"aliases", {"Ionian"}},
                            {"family", "major"},
                            {"parent", "major"},
                            {"mode", 1},
                            {"commonness", 8},
                            {"formula", {"1", "2", "3", "4", "5", "6", "7"}},
                            {"tags", {"diatonic"}},
                            {"description", "The major scale."}}}}};
    REQUIRE(Catalogue::fromJson(chords.dump(), scales.dump()).has_value());

    const std::vector<std::pair<std::string, Json>> chordFields{
        {"/format", 3},
        {"/version", "1"},
        {"/version", tooBig},
        {"/qualities", Json::object()},
        {"/qualities/0", "7"},
        {"/qualities/0/id", 7},
        {"/qualities/0/formula", "1 3 5"},
        {"/qualities/0/formula/1", 3},
        {"/qualities/0/optional", "5"},
        {"/qualities/0/optional/0", 5},
        {"/qualities/0/symbol", "7"},
        {"/qualities/0/symbol/pop", 7},
        {"/qualities/0/symbol/jazz", 7},
        {"/qualities/0/symbol/long", Json::array()},
        {"/qualities/0/aliases", "dom7"},
        {"/qualities/0/aliases/0", 7},
        {"/qualities/0/complexity", "2"},
        {"/qualities/0/complexity", 2.5},
        {"/qualities/0/complexity", tooBig},
        {"/qualities/0/minor", 0},
        {"/qualities/0/preferred", "true"},
    };
    const std::vector<std::pair<std::string, Json>> scaleFields{
        {"/format", Json::array()},
        {"/version", 1.0},
        {"/scales", "major"},
        {"/scales/0", 1},
        {"/scales/0/id", Json::object()},
        {"/scales/0/name", false},
        {"/scales/0/aliases", "Ionian"},
        {"/scales/0/aliases/0", 1},
        {"/scales/0/family", 1},
        {"/scales/0/parent", 1},
        {"/scales/0/mode", "1"},
        {"/scales/0/mode", tooBig},
        {"/scales/0/commonness", "8"},
        {"/scales/0/commonness", 0},
        {"/scales/0/commonness", 9},
        {"/scales/0/formula", "1 2 3"},
        {"/scales/0/formula/0", 1},
        {"/scales/0/tags", "diatonic"},
        {"/scales/0/tags/0", 1},
        {"/scales/0/description", 1},
    };

    for (const auto& [pointer, value] : chordFields)
    {
        auto broken = chords;
        broken[Json::json_pointer(pointer)] = value;
        INFO(broken.dump());
        const auto result = Catalogue::fromJson(broken.dump(), scales.dump());
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error().document == "chords");
        CHECK(result.error().path == loaderPath(pointer));
    }
    for (const auto& [pointer, value] : scaleFields)
    {
        auto broken = scales;
        broken[Json::json_pointer(pointer)] = value;
        INFO(broken.dump());
        const auto result = Catalogue::fromJson(chords.dump(), broken.dump());
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error().document == "scales");
        CHECK(result.error().path == loaderPath(pointer));
    }
}
