// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/PluginState.h"

#include "GuitarTestData.h"
#include "plugin/lab/LabSettings.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::plugin;

TEST_CASE("the default state is versioned and never empty", "[state]")
{
    const auto state = makeDefaultState();
    CHECK(state.hasType(ids::kState));
    CHECK(static_cast<int>(state.getProperty(ids::kFormatVersion)) == kCurrentStateVersion);
    CHECK(state.getChildWithName(ids::kPreferences).isValid());

    const auto xml = state.createXml();
    REQUIRE(xml != nullptr);
    CHECK(xml->toString().isNotEmpty());
}

TEST_CASE("restoring state rejects foreign or newer documents", "[state]")
{
    CHECK_FALSE(restoreState(juce::XmlElement("SomethingElse"), testdata::shippedTunings()).has_value());

    juce::XmlElement newer("GuitarComposerState");
    newer.setAttribute("formatVersion", kCurrentStateVersion + 1);
    CHECK_FALSE(restoreState(newer, testdata::shippedTunings()).has_value());

    const juce::XmlElement unversioned("GuitarComposerState");
    CHECK_FALSE(restoreState(unversioned, testdata::shippedTunings()).has_value());
}

TEST_CASE("the saved state holds no lab settings", "[state]")
{
    CHECK_FALSE(makeDefaultState().getChildWithName("Lab").isValid());
    CHECK_FALSE(makeDefaultState().getChildWithName(ids::kLabSettings).isValid());
}

TEST_CASE("restoring state drops lab inputs saved by older builds", "[state]")
{
    juce::XmlElement saved("GuitarComposerState");
    saved.setAttribute("formatVersion", kCurrentStateVersion);
    saved.createNewChildElement("Lab")->setAttribute("chordInput", "Dm7");
    const auto restored = restoreState(saved, testdata::shippedTunings());
    REQUIRE(restored.has_value());
    CHECK_FALSE(restored->getChildWithName("Lab").isValid());
}

TEST_CASE("restoring state keeps values and fills in missing sections", "[state]")
{
    juce::XmlElement saved("GuitarComposerState");
    saved.setAttribute("formatVersion", kCurrentStateVersion);
    saved.setAttribute("previewSound", 0);

    const auto restored = restoreState(saved, testdata::shippedTunings());
    REQUIRE(restored.has_value());
    CHECK_FALSE(static_cast<bool>(restored->getProperty(ids::kPreviewSound)));
    CHECK(restored->getChildWithName(ids::kPreferences).isValid());
}

TEST_CASE("display preferences round-trip through the state tree", "[state]")
{
    using namespace guitarcomposer::theory;

    DisplayOptions options;
    options.symbolStyle = SymbolStyle::Jazz;
    options.accidentals = Accidentals::Unicode;
    options.showSlashBass = false;
    options.spelling = SpellingPolicy::Flats;
    options.octaves = OctaveConvention::MiddleC3;
    options.numeralReference = NumeralReference::MajorOfTonic;
    options.inversionStyle = InversionStyle::SlashDegree;
    options.secondaryNumerals = false;

    const juce::ValueTree preferences(ids::kPreferences);
    storeDisplayOptions(preferences, options);
    CHECK(displayOptionsFrom(preferences) == options);
}

TEST_CASE("missing or unknown preference values fall back to defaults", "[state]")
{
    using namespace guitarcomposer::theory;

    CHECK(displayOptionsFrom(juce::ValueTree(ids::kPreferences)) == DisplayOptions{});

    juce::ValueTree preferences(ids::kPreferences);
    preferences.setProperty(ids::kSymbolStyle, "baroque", nullptr);
    CHECK(displayOptionsFrom(preferences).symbolStyle == SymbolStyle::Pop);
}
