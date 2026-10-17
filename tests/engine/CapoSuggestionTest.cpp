// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/CapoSuggestion.h"

#include "GuitarTestData.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <string>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::guitar;
using namespace testdata;

namespace
{

std::vector<theory::Chord> chordsOf(const std::vector<std::string>& symbols)
{
    std::vector<theory::Chord> chords;
    for (const auto& symbol : symbols)
    {
        chords.push_back(chordOf(symbol));
    }
    return chords;
}

std::vector<CapoOption> suggestionsFor(const std::vector<std::string>& symbols, const Profile& profile = {})
{
    return suggestCapo(chordsOf(symbols), profile, shippedSources());
}

std::size_t positionOfCapo(const std::vector<CapoOption>& options, const int capo)
{
    return static_cast<std::size_t>(std::ranges::find(options, capo, &CapoOption::capo) - options.begin());
}

} // namespace

TEST_CASE("open-position chords need no capo", "[capo]")
{
    const auto options = suggestionsFor({"G", "C", "D"});
    REQUIRE(options.size() == kDefaultHighestCapo + 1);
    CHECK(options.front().capo == 0);
    CHECK(options.front().playable());
}

TEST_CASE("a capo turns barre chords into open shapes", "[capo]")
{
    const auto options = suggestionsFor({"E", "A", "B"});
    CHECK(positionOfCapo(options, 2) < positionOfCapo(options, 0));

    const auto& capo2 = options[positionOfCapo(options, 2)];
    REQUIRE(capo2.playable());
    CHECK(capo2.shapes[0]->shape == Shape{{kMutedString, kMutedString, 0, 2, 3, 2}});
    CHECK(capo2.shapes[1]->shape == Shape{{3, 2, 0, 0, 0, 3}});
    CHECK(capo2.shapes[2]->shape == Shape{{kMutedString, 0, 2, 2, 2, 0}});
    CHECK(capo2.chords == std::vector{chordOf("D"), chordOf("G"), chordOf("A")});
}

TEST_CASE("the total adds up each chord's best score and the capo's cost", "[capo]")
{
    for (const auto options = suggestionsFor({"G", "C", "D"});
         const auto& [capo, total, chords, shapes] : options)
    {
        double sum = RankingWeights{}.capoFret * capo;
        for (const auto& shape : shapes)
        {
            sum += shape ? shape->score : 0.0;
        }
        CHECK(total == sum);
    }
}

TEST_CASE("capo positions that leave a chord without a shape come last", "[capo]")
{
    Profile easyOnly;
    easyOnly.preferences.difficulties = DifficultySet::of({Difficulty::Easy});
    const auto options = suggestionsFor({"Ab"}, easyOnly);
    const auto firstUnplayable =
        std::ranges::find_if(options, [](const CapoOption& option) { return !option.playable(); });
    REQUIRE(firstUnplayable != options.end());
    CHECK(std::all_of(firstUnplayable, options.end(),
                      [](const CapoOption& option) { return !option.playable(); }));
    CHECK(options.front().playable());
    CHECK_FALSE(options[positionOfCapo(options, 0)].playable());
}

TEST_CASE("the chord under a capo is the sounding chord moved down", "[capo]")
{
    CHECK(chordUnderCapo(chordOf("E"), 2) == chordOf("D"));
    CHECK(chordUnderCapo(chordOf("D/F#"), 2) == chordOf("C/E"));
    CHECK(chordUnderCapo(chordOf("G"), 0) == chordOf("G"));
}

TEST_CASE("the chord under a capo is spelled with the fewest accidentals", "[capo]")
{
    CHECK(chordUnderCapo(chordOf("E"), 1) == chordOf("Eb"));
    CHECK(chordUnderCapo(chordOf("C#m"), 1) == chordOf("Cm"));
    CHECK(chordUnderCapo(chordOf("F#"), 1) == chordOf("F"));
    CHECK(chordUnderCapo(chordOf("Gb"), 2) == chordOf("E"));
    CHECK(chordUnderCapo(chordOf("D/F#"), 1) == chordOf("Db/F"));
    CHECK(chordUnderCapo(chordOf("G#"), 2) == chordOf("F#"));
}

TEST_CASE("the capo stays below the highest usable fret", "[capo]")
{
    Profile shortNeck;
    shortNeck.highestFret = 5;
    const auto options = suggestionsFor({"C"}, shortNeck);
    CHECK(options.size() == 5);
}
