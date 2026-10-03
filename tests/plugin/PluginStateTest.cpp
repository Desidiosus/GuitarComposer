// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/PluginState.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::plugin;

TEST_CASE("the default state is versioned and never empty", "[state]")
{
    const auto state = makeDefaultState();
    CHECK(state.hasType(ids::kState));
    CHECK(static_cast<int>(state.getProperty(ids::kFormatVersion)) == kCurrentStateVersion);
    CHECK(state.getChildWithName(ids::kPreferences).isValid());
    CHECK(state.getChildWithName(ids::kLab).isValid());

    const auto xml = state.createXml();
    REQUIRE(xml != nullptr);
    CHECK(xml->toString().isNotEmpty());
}

TEST_CASE("restoring state rejects foreign or newer documents", "[state]")
{
    CHECK_FALSE(restoreState(juce::XmlElement("SomethingElse")).has_value());

    juce::XmlElement newer("GuitarComposerState");
    newer.setAttribute("formatVersion", kCurrentStateVersion + 1);
    CHECK_FALSE(restoreState(newer).has_value());

    const juce::XmlElement unversioned("GuitarComposerState");
    CHECK_FALSE(restoreState(unversioned).has_value());
}

TEST_CASE("restoring state fills in missing lab values with their defaults", "[state]")
{
    const auto defaults = makeDefaultState().getChildWithName(ids::kLab);
    CHECK(defaults.getProperty(ids::kNotesInput).toString().isNotEmpty());

    juce::XmlElement saved("GuitarComposerState");
    saved.setAttribute("formatVersion", kCurrentStateVersion);
    saved.createNewChildElement("Lab");
    const auto restored = restoreState(saved);
    REQUIRE(restored.has_value());
    CHECK(restored->getChildWithName(ids::kLab).isEquivalentTo(defaults));

    saved.getChildByName("Lab")->setAttribute("notesInput", "48 52");
    CHECK(restoreState(saved)->getChildWithName(ids::kLab).getProperty(ids::kNotesInput) == "48 52");
}

TEST_CASE("restoring state replaces invalid lab values with their defaults", "[state]")
{
    const auto defaults = makeDefaultState().getChildWithName(ids::kLab);
    const auto restoredLab = [](const juce::Identifier& id, const juce::String& value)
    {
        juce::XmlElement saved("GuitarComposerState");
        saved.setAttribute("formatVersion", kCurrentStateVersion);
        saved.createNewChildElement("Lab")->setAttribute(id, value);
        return restoreState(saved)->getChildWithName(ids::kLab);
    };

    for (const auto* notes : {"60 200", "-1", "60 x", "60.5", "99999999999 60"})
    {
        INFO(notes);
        CHECK(restoredLab(ids::kNameNotesSelection, notes).isEquivalentTo(defaults));
    }
    CHECK(restoredLab(ids::kNameNotesSelection, "0 64 127").getProperty(ids::kNameNotesSelection) ==
          "0 64 127");
    CHECK(restoredLab(ids::kChordInput, "Bb7(#11)").getProperty(ids::kChordInput) == "Bb7(#11)");
}

TEST_CASE("restoring state keeps values and fills in missing sections", "[state]")
{
    juce::XmlElement saved("GuitarComposerState");
    saved.setAttribute("formatVersion", kCurrentStateVersion);
    saved.setAttribute("previewSound", 0);

    const auto restored = restoreState(saved);
    REQUIRE(restored.has_value());
    CHECK_FALSE(static_cast<bool>(restored->getProperty(ids::kPreviewSound)));
    CHECK(restored->getChildWithName(ids::kPreferences).isValid());
    CHECK(restored->getChildWithName(ids::kLab).isValid());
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
