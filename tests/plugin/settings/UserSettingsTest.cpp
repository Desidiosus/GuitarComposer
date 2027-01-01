// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/settings/UserSettings.h"

#include "GuitarTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <nlohmann/json.hpp>
#include <string>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using Catch::Matchers::WithinRel;

TEST_CASE("user settings round-trip through JSON", "[user-settings]")
{
    UserSettings settings;
    settings.chordNames.symbolStyle = theory::SymbolStyle::Jazz;
    settings.chordNames.secondaryNumerals = false;
    settings.leftHanded = true;
    settings.fretboard = {
        .spacing = FretSpacing::Even, .capo = CapoLook::Bar, .frets = 21, .colour = FretboardColour::Violet};
    settings.chordRow.grid = GridStep::Sixteenth;
    settings.recording = {.detectionMode = analysis::DetectionMode::Complex, .playAsGuitarChords = false};
    settings.hand.highestFret = 15;
    settings.hand.preferences.fretRange = guitar::FretRange{.low = 3, .high = 7};
    settings.hand.preferences.difficulties = guitar::DifficultySet{}.with(guitar::Difficulty::Easy);
    settings.window = {
        .size = {.width = 1600, .height = 1000}, .fontPercent = 125, .theme = ColourTheme::Light, .statusBar = false};
    settings.knownShapes.insert(testdata::standardId(guitar::Shape{{-1, 3, 2, 0, 1, 0}}));
    settings.knownShapesOnly = true;
    CHECK(userSettingsFromJson(toJson(settings)) == settings);
}

TEST_CASE("writing keeps settings this build does not know", "[user-settings]")
{
    const auto written = toJson(UserSettings{}, R"({"version": 3, "beta": "on", "hand": {"capoHint": true}})");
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
    CHECK(UserSettings{}.fretboard == FretboardSettings{.spacing = FretSpacing::Gentle,
                                                        .capo = CapoLook::Nut,
                                                        .frets = kDefaultNeckFrets,
                                                        .colour = FretboardColour::Gold});
}

TEST_CASE("the chord row grid defaults to eighths", "[user-settings]")
{
    CHECK(userSettingsFromJson("{}")->chordRow.grid == GridStep::Eighth);
}

TEST_CASE("recordings use simple detection by default", "[user-settings]")
{
    CHECK(userSettingsFromJson("{}")->recording.detectionMode == analysis::DetectionMode::Simple);
}

TEST_CASE("recorded chords play as guitar chords by default", "[user-settings]")
{
    CHECK(userSettingsFromJson("{}")->recording.playAsGuitarChords);
}

TEST_CASE("a bad chord row grid falls back to eighths", "[user-settings]")
{
    CHECK(userSettingsFromJson(R"({"chordRow": {"grid": "1/3"}})")->chordRow.grid == GridStep::Eighth);
}

TEST_CASE("the chord row grid is written as a note value", "[user-settings]")
{
    UserSettings settings;
    settings.chordRow.grid = GridStep::Sixteenth;
    CHECK(nlohmann::json::parse(toJson(settings))["chordRow"] == nlohmann::json{{"grid", "1/16"}});
}

TEST_CASE("grid steps are measured in quarter note beats", "[user-settings]")
{
    CHECK_THAT(gridStepBeats(GridStep::Quarter), WithinRel(1.0));
    CHECK_THAT(gridStepBeats(GridStep::Eighth), WithinRel(0.5));
    CHECK_THAT(gridStepBeats(GridStep::Sixteenth), WithinRel(0.25));
}

TEST_CASE("bad setting values fall back one field at a time", "[user-settings]")
{
    const auto settings = userSettingsFromJson(R"({
        "chordNames": {"symbolStyle": "jazz", "secondaryNumerals": "yes"},
        "leftHanded": 1,
        "hand": {"highestFret": "15", "partialShapes": true, "difficulties": [], "fretRange": {"low": 9, "high": 4}},
        "knownShapes": ["nonsense", 5]
    })");
    REQUIRE(settings.has_value());
    const UserSettings defaults;
    CHECK(settings->chordNames.symbolStyle == theory::SymbolStyle::Jazz);
    CHECK(settings->chordNames.secondaryNumerals == defaults.chordNames.secondaryNumerals);
    CHECK(settings->leftHanded == defaults.leftHanded);
    CHECK(settings->hand.highestFret == defaults.hand.highestFret);
    CHECK(settings->hand.preferences.partialShapes);
    CHECK(settings->hand.preferences.difficulties == defaults.hand.preferences.difficulties);
    CHECK(settings->hand.preferences.fretRange ==
          guitar::FretRange{.low = 9, .high = 9 + guitar::kMinFretRangeSize - 1});
    CHECK(settings->knownShapes.empty());
}

TEST_CASE("the long symbol style reads as pop", "[user-settings]")
{
    const auto settings = userSettingsFromJson(R"({"chordNames": {"symbolStyle": "long"}})");
    REQUIRE(settings.has_value());
    CHECK(settings->chordNames.symbolStyle == theory::SymbolStyle::Pop);
}

TEST_CASE("settings saved with removed choices still load", "[user-settings]")
{
    const auto settings = userSettingsFromJson(R"({
        "chordNames": {"symbolStyle": "harte", "spelling": "flats", "numeralReference": "major"},
        "hand": {"shapeStyle": "open"}
    })");
    REQUIRE(settings.has_value());
    CHECK(*settings == UserSettings{});
}

TEST_CASE("chord names always use unicode slash bass c4 and slash degrees", "[user-settings]")
{
    const auto display = displayOptionsOf({.symbolStyle = theory::SymbolStyle::Jazz});
    CHECK(display.symbolStyle == theory::SymbolStyle::Jazz);
    CHECK(display.accidentals == theory::Accidentals::Unicode);
    CHECK(display.displaySlashBass);
    CHECK(display.octaves == theory::OctaveConvention::MiddleC4);
    CHECK(display.inversionStyle == theory::InversionStyle::SlashDegree);
}

TEST_CASE("bad window settings fall back one field at a time", "[user-settings]")
{
    const auto settings = userSettingsFromJson(R"({"window": {"size": {"width": 1440, "height": -1},
                                                  "fontPercent": 115, "theme": "light", "statusBar": "no"}})");
    REQUIRE(settings.has_value());
    constexpr WindowSettings kDefaults;
    CHECK(settings->window.size == kDefaults.size);
    CHECK(settings->window.fontPercent == kDefaults.fontPercent);
    CHECK(settings->window.theme == ColourTheme::Light);
    CHECK(settings->window.statusBar == kDefaults.statusBar);
}

TEST_CASE("bad fretboard settings fall back one field at a time", "[user-settings]")
{
    const auto settings =
        userSettingsFromJson(R"({"fretboard": {"spacing": "realistic", "capo": "clamp", "frets": 30}})");
    REQUIRE(settings.has_value());
    CHECK(settings->fretboard.spacing == FretSpacing::Realistic);
    CHECK(settings->fretboard.capo == CapoLook::Nut);
    CHECK(settings->fretboard.frets == kDefaultNeckFrets);
}

TEST_CASE("fretboard settings are written by name", "[user-settings]")
{
    UserSettings settings;
    settings.fretboard = {
        .spacing = FretSpacing::Even, .capo = CapoLook::Bar, .frets = 24, .colour = FretboardColour::Rose};
    const auto document = nlohmann::json::parse(toJson(settings));
    CHECK(document["fretboard"] ==
          nlohmann::json{{"spacing", "even"}, {"capo", "bar"}, {"frets", 24}, {"colour", "rose"}});
}

TEST_CASE("a bad fretboard colour falls back to muted gold", "[user-settings]")
{
    const auto settings = userSettingsFromJson(R"({"fretboard": {"colour": "teal"}})");
    REQUIRE(settings.has_value());
    CHECK(settings->fretboard.colour == FretboardColour::Gold);
}

TEST_CASE("a neck shorter than the minimum falls back to the default", "[user-settings]")
{
    const auto settings =
        userSettingsFromJson(R"({"fretboard": {"frets": )" + std::to_string(kMinNeckFrets - 1) + "}}");
    REQUIRE(settings.has_value());
    CHECK(settings->fretboard.frets == kDefaultNeckFrets);
}
