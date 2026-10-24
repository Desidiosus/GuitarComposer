// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/PluginState.h"

#include "GuitarTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <initializer_list>
#include <utility>
#include <vector>

using namespace guitarcomposer::plugin;

namespace
{

using LabValue = std::pair<juce::Identifier, juce::String>;
using LabValues = std::initializer_list<LabValue>;

juce::ValueTree restoredLab(const LabValues values,
                            const guitarcomposer::theory::Catalogue& catalogue = testdata::shippedCatalogue())
{
    juce::XmlElement saved("GuitarComposerState");
    saved.setAttribute("formatVersion", kCurrentStateVersion);
    auto* lab = saved.createNewChildElement("Lab");
    for (const auto& [id, value] : values)
    {
        lab->setAttribute(id, value);
    }
    return restoreState(saved, catalogue, testdata::shippedTunings())->getChildWithName(ids::kLab);
}

} // namespace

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
    CHECK_FALSE(restoreState(juce::XmlElement("SomethingElse"), testdata::shippedCatalogue(),
                             testdata::shippedTunings())
                    .has_value());

    juce::XmlElement newer("GuitarComposerState");
    newer.setAttribute("formatVersion", kCurrentStateVersion + 1);
    CHECK_FALSE(restoreState(newer, testdata::shippedCatalogue(), testdata::shippedTunings()).has_value());

    const juce::XmlElement unversioned("GuitarComposerState");
    CHECK_FALSE(
        restoreState(unversioned, testdata::shippedCatalogue(), testdata::shippedTunings()).has_value());
}

TEST_CASE("restoring state fills in missing lab values with their defaults", "[state]")
{
    const auto defaults = makeDefaultState().getChildWithName(ids::kLab);
    CHECK(defaults.getProperty(ids::kNotesInput).toString().isNotEmpty());

    juce::XmlElement saved("GuitarComposerState");
    saved.setAttribute("formatVersion", kCurrentStateVersion);
    saved.createNewChildElement("Lab");
    const auto restored = restoreState(saved, testdata::shippedCatalogue(), testdata::shippedTunings());
    REQUIRE(restored.has_value());
    CHECK(restored->getChildWithName(ids::kLab).isEquivalentTo(defaults));

    saved.getChildByName("Lab")->setAttribute("notesInput", "48 52");
    CHECK(restoreState(saved, testdata::shippedCatalogue(), testdata::shippedTunings())
              ->getChildWithName(ids::kLab)
              .getProperty(ids::kNotesInput) == "48 52");
}

TEST_CASE("restoring state replaces invalid lab values with their defaults", "[state]")
{
    const auto defaults = makeDefaultState().getChildWithName(ids::kLab);

    for (const auto* notes : {"60 200", "-1", "60 x", "60.5", "99999999999 60"})
    {
        INFO(notes);
        CHECK(restoredLab({{ids::kNameNotesSelection, notes}}).isEquivalentTo(defaults));
    }
    CHECK(restoredLab({{ids::kNameNotesSelection, "0 64 127"}}).getProperty(ids::kNameNotesSelection) ==
          "0 64 127");
    CHECK(restoredLab({{ids::kChordInput, "Bb7(#11)"}}).getProperty(ids::kChordInput) == "Bb7(#11)");
}

TEST_CASE("restoring state replaces Scale and Roman values the tabs cannot show", "[state]")
{
    const auto catalogue = guitarcomposer::theory::Catalogue::fromJson(
                               R"({"format": "guitarcomposer.chords", "version": 1, "qualities": []})",
                               R"({"format": "guitarcomposer.scales", "version": 1, "scales": [
                                   {"id": "major", "name": "Major", "commonness": 8, "formula": ["1","2","3","4","5","6","7"]},
                                   {"id": "major-pentatonic", "name": "Major pentatonic", "commonness": 5, "formula": ["1","2","3","5","6"]}]})")
                               .value();
    const auto restored = [&](const LabValues values) { return restoredLab(values, catalogue); };
    const auto defaults = makeDefaultState().getChildWithName(ids::kLab);

    const std::vector<LabValue> invalid{
        {ids::kScaleTonic, "12"},    {ids::kScaleTonic, "-1"},  {ids::kRomanTonic, "C"},
        {ids::kScaleId, "lydian"},   {ids::kRomanScale, ""},    {ids::kScaleStack, "-1"},
        {ids::kScaleStack, "0"},     {ids::kScaleStack, "8"},   {ids::kScaleStack, "101"},
        {ids::kScaleDegree, "0"},    {ids::kScaleDegree, "99"}, {ids::kScaleDegree, "8"},
        {ids::kScaleDegree, "five"},
    };
    for (const auto& [id, value] : invalid)
    {
        INFO(id.toString() << " = " << value);
        CHECK(restored({{id, value}}).isEquivalentTo(defaults));
    }

    const auto valid = restored({{ids::kScaleTonic, "11"},
                                 {ids::kRomanTonic, "3"},
                                 {ids::kScaleId, "major-pentatonic"},
                                 {ids::kRomanScale, "major-pentatonic"},
                                 {ids::kScaleStack, juce::String(kScaleNotesStack)},
                                 {ids::kScaleDegree, "4"}});
    CHECK(static_cast<int>(valid.getProperty(ids::kScaleTonic)) == 11);
    CHECK(static_cast<int>(valid.getProperty(ids::kRomanTonic)) == 3);
    CHECK(valid.getProperty(ids::kScaleId) == "major-pentatonic");
    CHECK(valid.getProperty(ids::kRomanScale) == "major-pentatonic");
    CHECK(static_cast<int>(valid.getProperty(ids::kScaleStack)) == kScaleNotesStack);
    CHECK(static_cast<int>(valid.getProperty(ids::kScaleDegree)) == 4);
    CHECK(static_cast<int>(restored({{ids::kScaleStack, "7"}}).getProperty(ids::kScaleStack)) == 7);
    CHECK(static_cast<int>(restored({{ids::kScaleDegree, "7"}}).getProperty(ids::kScaleDegree)) == 7);
}

TEST_CASE("restoring state replaces Transform values the tab cannot show", "[state]")
{
    const auto defaults = makeDefaultState().getChildWithName(ids::kLab);

    const std::vector<LabValue> invalid{
        {ids::kTransformTonic, "12"},     {ids::kTransformTargetTonic, "-1"},
        {ids::kTransformScale, "nope"},   {ids::kTransformTargetScale, ""},
        {ids::kTransformOperation, "3"},  {ids::kTransformOperation, "rotate"},
        {ids::kTransformSemitones, "12"}, {ids::kTransformSemitones, "-12"},
        {ids::kTransformSemitones, "up"},
    };
    for (const auto& [id, value] : invalid)
    {
        INFO(id.toString() << " = " << value);
        CHECK(restoredLab({{id, value}}).isEquivalentTo(defaults));
    }

    const std::vector<LabValue> valid{
        {ids::kTransformTonic, "11"},
        {ids::kTransformTargetTonic, "7"},
        {ids::kTransformScale, "dorian"},
        {ids::kTransformTargetScale, "major-pentatonic"},
        {ids::kTransformOperation, "map-to-scale"},
        {ids::kTransformSemitones, "-11"},
        {ids::kTransformChords, "Dm7 G7 Cmaj7"},
    };
    for (const auto& [id, value] : valid)
    {
        INFO(id.toString() << " = " << value);
        CHECK(restoredLab({{id, value}}).getProperty(id).toString() == value);
    }
}

TEST_CASE("restoring state replaces Scale finder values the tab cannot show", "[state]")
{
    const auto catalogue = guitarcomposer::theory::Catalogue::fromJson(
                               R"({"format": "guitarcomposer.chords", "version": 1, "qualities": []})",
                               R"({"format": "guitarcomposer.scales", "version": 1, "scales": [
                                   {"id": "major", "name": "Major", "family": "major", "tags": ["bright"],
                                    "commonness": 8, "formula": ["1","2","3","4","5","6","7"]}]})")
                               .value();
    const auto restored = [&](const LabValues values) { return restoredLab(values, catalogue); };
    const auto defaults = makeDefaultState().getChildWithName(ids::kLab);

    const std::vector<LabValue> invalid{
        {ids::kScaleFinderRoot, "12"},
        {ids::kScaleFinderRoot, "-2"},
        {ids::kScaleFinderRoot, "C"},
        {ids::kScaleFinderRequireChords, "maybe"},
        {ids::kScaleFinderFamily, "pentatonic"},
        {ids::kScaleFinderMoodTag, "dark"},
    };
    for (const auto& [id, value] : invalid)
    {
        INFO(id.toString() << " = " << value);
        CHECK(restored({{id, value}}).isEquivalentTo(defaults));
    }

    const std::vector<LabValue> valid{
        {ids::kScaleFinderRoot, "11"},         {ids::kScaleFinderRoot, juce::String(kAnyScaleRoot)},
        {ids::kScaleFinderRequireChords, "1"}, {ids::kScaleFinderFamily, "major"},
        {ids::kScaleFinderMoodTag, "bright"},  {ids::kScaleFinderNotes, "C Eb G"},
        {ids::kScaleFinderChords, "Cm7 F7"},   {ids::kScaleFinderSearch, "dorian"},
    };
    for (const auto& [id, value] : valid)
    {
        INFO(id.toString() << " = " << value);
        CHECK(restored({{id, value}}).getProperty(id).toString() == value);
    }
}

TEST_CASE("the Scale tab's degree follows the scale's size", "[state]")
{
    CHECK(scaleDegreeWithin(7, 6) == 6);
    CHECK(scaleDegreeWithin(5, 6) == 5);
    CHECK(scaleDegreeWithin(4, 6) == 4);
    CHECK(scaleDegreeWithin(7, 0) == 5);
}

TEST_CASE("restoring state keeps values and fills in missing sections", "[state]")
{
    juce::XmlElement saved("GuitarComposerState");
    saved.setAttribute("formatVersion", kCurrentStateVersion);
    saved.setAttribute("previewSound", 0);

    const auto restored = restoreState(saved, testdata::shippedCatalogue(), testdata::shippedTunings());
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
