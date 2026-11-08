// SPDX-License-Identifier: GPL-3.0-or-later
#include "GuitarTestData.h"
#include "engine/guitar/instrument/TuningCatalogue.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::guitar;
using testdata::shippedTunings;
using testdata::tuningNamed;

namespace
{

std::vector<std::int32_t> openMidiOf(const Tuning& tuning)
{
    std::vector<std::int32_t> midi;
    for (std::int32_t string = 0; string < tuning.stringCount(); ++string)
    {
        midi.push_back(tuning.openMidi(string));
    }
    return midi;
}

std::string tuningsJson(const std::string& entries)
{
    return R"({"format": "guitarcomposer.tunings", "version": 1, "tunings": [)" + entries + "]}";
}

data::LoadError loadErrorOf(const std::string& entries)
{
    const auto loaded = TuningCatalogue::fromJson(tuningsJson(entries));
    REQUIRE_FALSE(loaded.has_value());
    return loaded.error();
}

} // namespace

TEST_CASE("standard tuning runs from E2 to E4", "[tuning]")
{
    CHECK(openMidiOf(standardTuning()) == std::vector{40, 45, 50, 55, 59, 64});
    CHECK(standardTuning().intervals() == std::vector{5, 5, 5, 4, 5});
}

TEST_CASE("a typed tuning reads pitches thickest string first", "[tuning]")
{
    const auto dadgad = parseTuning("D2 A2 D3 G3 A3 D4");
    REQUIRE(dadgad.has_value());
    CHECK(openMidiOf(*dadgad) == std::vector{38, 45, 50, 55, 57, 62});
    CHECK(dadgad->category == TuningCategory::Custom);
    CHECK(formatTuning(*dadgad) == "D2 A2 D3 G3 A3 D4");
}

TEST_CASE("re-entrant tunings keep their string order", "[tuning]")
{
    const auto ukulele = parseTuning("G4 C4 E4 A4");
    REQUIRE(ukulele.has_value());
    CHECK(openMidiOf(*ukulele) == std::vector{67, 60, 64, 69});
    CHECK(ukulele->intervals() == std::vector{-7, 4, 5});
}

TEST_CASE("a typed tuning reports the bad pitch and string count", "[tuning]")
{
    const auto badPitch = parseTuning("E2 A2 H3 G3");
    REQUIRE_FALSE(badPitch.has_value());
    CHECK(badPitch.error().position == 6);

    CHECK_FALSE(parseTuning("E2 A2 D3").has_value());
    CHECK_FALSE(parseTuning("B0 E1 A1 D2 G2 C3 F3 B3 E4").has_value());
}

TEST_CASE("the shipped tunings cover every family", "[tuning][data]")
{
    const auto& tunings = shippedTunings();
    REQUIRE(tunings.find("standard") != nullptr);
    CHECK(*tunings.find("standard") == standardTuning());
    CHECK(openMidiOf(*tunings.find("drop-d")) == std::vector{38, 45, 50, 55, 59, 64});
    CHECK(openMidiOf(*tunings.find("dadgad")) == std::vector{38, 45, 50, 55, 57, 62});
    CHECK(openMidiOf(*tunings.find("ukulele")) == std::vector{67, 60, 64, 69});
    CHECK(tunings.find("bass-4")->stringCount() == 4);
    CHECK(tunings.find("banjo")->stringCount() == 5);
    CHECK(tunings.find("seven-string")->stringCount() == 7);
    CHECK(tunings.find("eight-string")->stringCount() == 8);
    CHECK(tunings.find("all-fourths")->intervals() == std::vector{5, 5, 5, 5, 5});

    for (const auto category :
         {TuningCategory::Standard, TuningCategory::Open, TuningCategory::Drop, TuningCategory::Regular,
          TuningCategory::Bass, TuningCategory::Baritone, TuningCategory::Extended, TuningCategory::Other})
    {
        INFO(categoryName(category));
        CHECK(std::ranges::any_of(tunings.tunings(),
                                  [category](const Tuning& tuning) { return tuning.category == category; }));
    }
}

TEST_CASE("the tuning loader reports the offending path", "[tuning]")
{
    const std::string valid = R"({"id": "a", "name": "A", "category": "open", "strings": ["E2", "A2", "D3", "G3"]})";
    CHECK(TuningCatalogue::fromJson(tuningsJson(valid)).has_value());

    CHECK(loadErrorOf(valid + "," + valid).path == "tunings[1].id");
    CHECK(loadErrorOf(R"({"id": "a", "name": "A", "category": "weird", "strings": ["E2", "A2", "D3", "G3"]})").path ==
          "tunings[0].category");
    CHECK(loadErrorOf(R"({"id": "a", "name": "A", "category": "custom", "strings": ["E2", "A2", "D3", "G3"]})").path ==
          "tunings[0].category");
    CHECK(loadErrorOf(R"({"id": "a", "name": "A", "category": "open", "strings": ["E2", "A2", "D3"]})").path ==
          "tunings[0].strings");
    CHECK(loadErrorOf(R"({"id": "a", "name": "A", "category": "open", "strings": ["E2", "A2", "X3", "G3"]})").path ==
          "tunings[0].strings[2]");
    CHECK(loadErrorOf(R"({"id": "a", "name": "A", "category": "open", "strings": ["E2", "A2", "D3", "G11"]})").path ==
          "tunings[0].strings[3]");
}

TEST_CASE("only six string guitar tunings are supported", "[tuning]")
{
    for (const auto* id : {"standard", "drop-d", "dadgad", "baritone-b"})
    {
        INFO(id);
        CHECK(isSupportedTuning(tuningNamed(id)));
    }
    for (const auto* id : {"bass-4", "bass-6", "seven-string", "ukulele"})
    {
        INFO(id);
        CHECK_FALSE(isSupportedTuning(tuningNamed(id)));
    }
    auto otherInstrument = standardTuning();
    otherInstrument.category = TuningCategory::Other;
    CHECK_FALSE(isSupportedTuning(otherInstrument));

    const auto supported = shippedTunings().supportedTunings();
    REQUIRE_FALSE(supported.empty());
    CHECK(supported.front().id == "standard");
    CHECK(std::ranges::all_of(supported, isSupportedTuning));
    CHECK(std::ranges::none_of(supported, [](const Tuning& tuning) { return tuning.id == "bass-6"; }));
}
