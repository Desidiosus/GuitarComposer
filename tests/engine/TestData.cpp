// SPDX-License-Identifier: GPL-3.0-or-later
#include "TestHelpers.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/chords/ChordParser.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <variant>
#include <vector>

using namespace guitarcomposer::theory;
using namespace testdata;

namespace
{

std::optional<std::vector<Interval>> parsedFormula(const std::string& symbol)
{
    const auto parsed = parseChord("C" + symbol);
    if (!parsed || !std::holds_alternative<Chord>(*parsed))
    {
        return std::nullopt;
    }
    return std::get<Chord>(*parsed).formula();
}

} // namespace

TEST_CASE("the shipped catalogues load and are large enough", "[data]")
{
    CHECK(shippedCatalogue().qualities().size() >= 250);
    CHECK(shippedCatalogue().scales().size() >= 50);
}

TEST_CASE("every stored symbol and alias parses back to its formula", "[data]")
{
    for (const auto& quality : shippedCatalogue().qualities())
    {
        std::vector symbols{quality.symbols.pop};
        if (!quality.symbols.jazz.empty())
        {
            symbols.push_back(quality.symbols.jazz);
        }
        symbols.insert(symbols.end(), quality.aliases.begin(), quality.aliases.end());

        for (const auto& symbol : symbols)
        {
            INFO(quality.id << ": C" << symbol);
            const auto formula = parsedFormula(symbol);
            REQUIRE(formula.has_value());
            CHECK(*formula == quality.formula);
        }
        CHECK_FALSE(quality.symbols.longName.empty());
    }
}

TEST_CASE("qualities sharing a mask mark exactly one as preferred", "[data]")
{
    std::map<std::uint16_t, std::int32_t> counts;
    std::map<std::uint16_t, std::int32_t> preferred;
    for (const auto& quality : shippedCatalogue().qualities())
    {
        ++counts[quality.mask.mask()];
        preferred[quality.mask.mask()] += quality.preferred ? 1 : 0;
    }
    for (const auto& [mask, count] : counts)
    {
        INFO("mask " << mask);
        if (count > 1)
        {
            CHECK(preferred[mask] == 1);
        }
    }
}

TEST_CASE("the best quality for each mask is the first of all qualities with that mask", "[data]")
{
    for (std::uint16_t bits = 0; bits < kPitchClassSetCount; ++bits)
    {
        const auto mask = PitchClassSet::fromMask(bits);
        const auto all = shippedCatalogue().qualitiesWithMask(mask);
        INFO("mask " << bits);
        CHECK(shippedCatalogue().bestQualityWithMask(mask) == (all.empty() ? nullptr : all.front()));
    }
}

TEST_CASE("every scale the product spec lists is present", "[data]")
{
    const std::vector<std::string> required{"major",
                                            "dorian",
                                            "phrygian",
                                            "lydian",
                                            "mixolydian",
                                            "aeolian",
                                            "locrian",
                                            "harmonic-minor",
                                            "locrian-natural-6",
                                            "ionian-augmented",
                                            "ukrainian-dorian",
                                            "phrygian-dominant",
                                            "lydian-sharp-2",
                                            "super-locrian-double-flat-7",
                                            "melodic-minor",
                                            "dorian-flat-2",
                                            "lydian-augmented",
                                            "lydian-dominant",
                                            "mixolydian-flat-6",
                                            "locrian-natural-2",
                                            "altered",
                                            "harmonic-major",
                                            "dorian-flat-5",
                                            "phrygian-flat-4",
                                            "lydian-flat-3",
                                            "mixolydian-flat-2",
                                            "lydian-augmented-sharp-2",
                                            "locrian-double-flat-7",
                                            "neapolitan-major",
                                            "neapolitan-minor",
                                            "double-harmonic",
                                            "hungarian-minor",
                                            "persian",
                                            "major-pentatonic",
                                            "minor-pentatonic",
                                            "suspended-pentatonic",
                                            "blues-minor-pentatonic",
                                            "blues-major-pentatonic",
                                            "blues",
                                            "hirajoshi",
                                            "insen",
                                            "kumoi",
                                            "ritsu",
                                            "ryo",
                                            "miyako-bushi",
                                            "ryukyu",
                                            "whole-tone",
                                            "diminished-half-whole",
                                            "diminished-whole-half",
                                            "bebop-dominant",
                                            "bebop-major",
                                            "bebop-dorian",
                                            "bebop-melodic-minor"};
    for (const auto& id : required)
    {
        INFO(id);
        CHECK(shippedCatalogue().scale(id) != nullptr);
    }
}

TEST_CASE("scale commonness falls tier by tier from major and minor to Japanese scales", "[data]")
{
    constexpr std::int32_t kExoticTier = 6;
    constexpr std::size_t kTierCount = 8;
    const std::map<std::string, std::int32_t> namedTiers{
        {"major", 0},
        {"aeolian", 0},
        {"harmonic-minor", 1},
        {"harmonic-major", 1},
        {"melodic-minor", 1},
        {"mixolydian", 2},
        {"major-pentatonic", 3},
        {"minor-pentatonic", 3},
        {"suspended-pentatonic", 3},
        {"blues-minor-pentatonic", 3},
        {"blues-major-pentatonic", 3},
        {"blues", 4},
        {"major-blues", 4},
        {"altered", 4},
        {"dorian", 5},
        {"phrygian", 5},
        {"lydian", 5},
        {"locrian", 5},
        {"whole-tone", 7},
        {"hirajoshi", 7},
        {"insen", 7},
        {"kumoi", 7},
        {"iwato", 7},
        {"ritsu", 7},
        {"ryo", 7},
        {"yo", 7},
        {"miyako-bushi", 7},
        {"ryukyu", 7},
    };
    std::map<std::int32_t, std::set<std::int32_t>> valuesByTier;
    for (const auto& scale : shippedCatalogue().scales())
    {
        const auto named = namedTiers.find(scale.id);
        valuesByTier[named == namedTiers.end() ? kExoticTier : named->second].insert(scale.commonness);
    }

    REQUIRE(valuesByTier.size() == kTierCount);
    std::optional<std::int32_t> higher;
    for (const auto& [tier, values] : valuesByTier)
    {
        INFO("tier " << tier);
        REQUIRE(values.size() == 1);
        if (higher)
        {
            CHECK(*values.begin() < *higher);
        }
        higher = *values.begin();
    }
}

TEST_CASE("scale tags come from the controlled vocabulary", "[data]")
{
    const std::set<std::string> vocabulary{
        "bright",   "dark",      "warm",      "cold",        "dreamy",  "mysterious", "exotic",
        "tense",    "unstable",  "ambiguous", "melancholic", "hopeful", "triumphant", "majestic",
        "playful",  "bluesy",    "jazzy",     "spiritual",   "serene",  "eerie",      "aggressive",
        "romantic", "nostalgic", "heroic",    "sad",         "joyful"};
    for (const auto& scale : shippedCatalogue().scales())
    {
        for (const auto& tag : scale.tags)
        {
            INFO(scale.id << ": " << tag);
            CHECK(vocabulary.contains(tag));
        }
    }
}
