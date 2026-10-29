// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/UserSettings.h"

#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;

TEST_CASE("user settings round-trip through JSON", "[user-settings]")
{
    UserSettings settings;
    settings.display.symbolStyle = theory::SymbolStyle::Jazz;
    settings.display.secondaryNumerals = false;
    settings.leftHanded = true;
    settings.hand.highestFret = 15;
    settings.hand.preferences.region = guitar::FretRegion{.low = 3, .high = 7};
    settings.hand.preferences.difficulties = guitar::DifficultySet{}.with(guitar::Difficulty::Easy);
    settings.knownShapes.insert(
        guitar::ShapeKey::of(guitar::Shape{{-1, 3, 2, 0, 1, 0}}, guitar::standardTuning()));
    CHECK(userSettingsFromJson(toJson(settings)) == settings);
}

TEST_CASE("writing keeps settings this build does not know", "[user-settings]")
{
    const auto written =
        toJson(UserSettings{}, R"({"version": 2, "theme": "dark", "hand": {"capoHint": true}})");
    const auto document = nlohmann::json::parse(written);
    CHECK(document["theme"] == "dark");
    CHECK(document["hand"]["capoHint"] == true);
    CHECK(document["version"] == 2);
    CHECK(userSettingsFromJson(written) == UserSettings{});
}

TEST_CASE("text that is not a JSON object gives no settings", "[user-settings]")
{
    CHECK_FALSE(userSettingsFromJson("{oops").has_value());
    CHECK_FALSE(userSettingsFromJson("[]").has_value());
    CHECK_FALSE(userSettingsFromJson("").has_value());
}

TEST_CASE("an empty JSON object gives the default settings", "[user-settings]")
{
    CHECK(userSettingsFromJson("{}") == UserSettings{});
}

TEST_CASE("bad setting values fall back one field at a time", "[user-settings]")
{
    const auto settings = userSettingsFromJson(R"({
        "display": {"symbolStyle": "jazz", "spelling": 3},
        "leftHanded": 1,
        "hand": {"highestFret": "15", "maxSpan": 99, "maxFingers": 3, "shapeStyle": "barre",
                 "difficulties": [], "region": {"low": 9, "high": 4}},
        "knownShapes": ["nonsense", 5]
    })");
    REQUIRE(settings.has_value());
    const UserSettings defaults;
    CHECK(settings->display.symbolStyle == theory::SymbolStyle::Jazz);
    CHECK(settings->display.spelling == defaults.display.spelling);
    CHECK(settings->leftHanded == defaults.leftHanded);
    CHECK(settings->hand.highestFret == defaults.hand.highestFret);
    CHECK(settings->hand.maxSpan == defaults.hand.maxSpan);
    CHECK(settings->hand.maxFingers == 3);
    CHECK(settings->hand.preferences.style == guitar::ShapeStyle::Barre);
    CHECK(settings->hand.preferences.difficulties == defaults.hand.preferences.difficulties);
    CHECK(settings->hand.preferences.region == guitar::FretRegion{.low = 9, .high = 9});
    CHECK(settings->knownShapes.empty());
}

TEST_CASE("a hand-limit edit gives the new hand settings", "[user-settings]")
{
    const guitar::Profile before;
    auto after = before;
    after.maxSpan = guitar::kMinSpan;
    after.highestFret = guitar::kFretLimit + 1;
    const auto hand = changedHand(before, after);
    REQUIRE(hand.has_value());
    CHECK(hand->maxSpan == guitar::kMinSpan);
    CHECK(hand->highestFret == guitar::kFretLimit);
}

TEST_CASE("a tuning or capo edit leaves the hand settings alone", "[user-settings]")
{
    const guitar::Profile before;
    auto after = before;
    after.capo = 3;
    after.tuning = guitar::parseTuning("D2 A2 D3 G3 A3 D4").value();
    CHECK_FALSE(changedHand(before, after).has_value());
}

TEST_CASE("hand settings join the song's tuning and capo", "[user-settings]")
{
    guitar::Profile song;
    song.capo = 7;
    HandSettings hand;
    hand.highestFret = 5;
    const auto profile = withHand(song, hand);
    CHECK(profile.highestFret == 5);
    CHECK(profile.capo == 4);
    CHECK(handOf(profile) == hand);
}

TEST_CASE("a hand edit keeps limits that another instance changed", "[user-settings]")
{
    const HandSettings before;
    auto edited = before;
    edited.highestFret = 5;
    auto stored = before;
    stored.maxSpan = guitar::kMinSpan;

    applyChanges(stored, before, edited);
    CHECK(stored.highestFret == 5);
    CHECK(stored.maxSpan == guitar::kMinSpan);
}

TEST_CASE("a display edit keeps options that another instance changed", "[user-settings]")
{
    const theory::DisplayOptions before;
    auto edited = before;
    edited.symbolStyle = theory::SymbolStyle::Jazz;
    auto stored = before;
    stored.secondaryNumerals = !before.secondaryNumerals;

    applyChanges(stored, before, edited);
    CHECK(stored.symbolStyle == theory::SymbolStyle::Jazz);
    CHECK(stored.secondaryNumerals == !before.secondaryNumerals);
}
