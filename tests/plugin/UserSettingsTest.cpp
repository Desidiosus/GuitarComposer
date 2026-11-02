// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/UserSettings.h"

#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;

TEST_CASE("user settings round-trip through JSON", "[user-settings]")
{
    UserSettings settings;
    settings.chordNames.symbolStyle = theory::SymbolStyle::Jazz;
    settings.chordNames.secondaryNumerals = false;
    settings.leftHanded = true;
    settings.hand.highestFret = 15;
    settings.hand.preferences.region = guitar::FretRegion{.low = 3, .high = 7};
    settings.hand.preferences.difficulties = guitar::DifficultySet{}.with(guitar::Difficulty::Easy);
    settings.window = {.size = {.width = 1600, .height = 1000},
                       .scalePercent = 125,
                       .theme = ColourTheme::Light,
                       .statusBar = false};
    settings.knownShapes.insert(
        guitar::ShapeKey::of(guitar::Shape{{-1, 3, 2, 0, 1, 0}}, guitar::standardTuning()));
    CHECK(userSettingsFromJson(toJson(settings)) == settings);
}

TEST_CASE("writing keeps settings this build does not know", "[user-settings]")
{
    const auto written =
        toJson(UserSettings{}, R"({"version": 3, "beta": "on", "hand": {"capoHint": true}})");
    const auto document = nlohmann::json::parse(written);
    CHECK(document["beta"] == "on");
    CHECK(document["hand"]["capoHint"] == true);
    CHECK(document["version"] == 3);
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
        "chordNames": {"symbolStyle": "jazz", "spelling": 3},
        "leftHanded": 1,
        "hand": {"highestFret": "15", "maxSpan": 99, "maxFingers": 3, "shapeStyle": "barre",
                 "difficulties": [], "region": {"low": 9, "high": 4}},
        "knownShapes": ["nonsense", 5]
    })");
    REQUIRE(settings.has_value());
    const UserSettings defaults;
    CHECK(settings->chordNames.symbolStyle == theory::SymbolStyle::Jazz);
    CHECK(settings->chordNames.spelling == defaults.chordNames.spelling);
    CHECK(settings->leftHanded == defaults.leftHanded);
    CHECK(settings->hand.highestFret == defaults.hand.highestFret);
    CHECK(settings->hand.maxSpan == defaults.hand.maxSpan);
    CHECK(settings->hand.maxFingers == 3);
    CHECK(settings->hand.preferences.style == guitar::ShapeStyle::Barre);
    CHECK(settings->hand.preferences.difficulties == defaults.hand.preferences.difficulties);
    CHECK(settings->hand.preferences.region ==
          guitar::FretRegion{.low = 9, .high = 9 + guitar::kMinRegionFrets - 1});
    CHECK(settings->knownShapes.empty());
}

TEST_CASE("the long symbol style reads as pop", "[user-settings]")
{
    const auto settings = userSettingsFromJson(R"({"chordNames": {"symbolStyle": "long"}})");
    REQUIRE(settings.has_value());
    CHECK(settings->chordNames.symbolStyle == theory::SymbolStyle::Pop);
}

TEST_CASE("chord names always use unicode slash bass c4 and slash degrees", "[user-settings]")
{
    const auto display = displayOptionsOf({.symbolStyle = theory::SymbolStyle::Jazz});
    CHECK(display.symbolStyle == theory::SymbolStyle::Jazz);
    CHECK(display.accidentals == theory::Accidentals::Unicode);
    CHECK(display.showSlashBass);
    CHECK(display.octaves == theory::OctaveConvention::MiddleC4);
    CHECK(display.inversionStyle == theory::InversionStyle::SlashDegree);
}

TEST_CASE("bad window settings fall back one field at a time", "[user-settings]")
{
    const auto settings = userSettingsFromJson(R"({"window": {"size": {"width": 1440, "height": -1},
                                                  "scalePercent": 115, "theme": "light", "statusBar": "no"}})");
    REQUIRE(settings.has_value());
    constexpr WindowSettings kDefaults;
    CHECK(settings->window.size == kDefaults.size);
    CHECK(settings->window.scalePercent == kDefaults.scalePercent);
    CHECK(settings->window.theme == ColourTheme::Light);
    CHECK(settings->window.statusBar == kDefaults.statusBar);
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

TEST_CASE("a chord name edit keeps options that another instance changed", "[user-settings]")
{
    constexpr ChordNameSettings kBefore;
    auto edited = kBefore;
    edited.symbolStyle = theory::SymbolStyle::Jazz;
    auto stored = kBefore;
    stored.secondaryNumerals = !kBefore.secondaryNumerals;

    applyChanges(stored, kBefore, edited);
    CHECK(stored.symbolStyle == theory::SymbolStyle::Jazz);
    CHECK(stored.secondaryNumerals == !kBefore.secondaryNumerals);
}
