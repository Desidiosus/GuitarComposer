// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/InstrumentState.h"

#include "GuitarTestData.h"
#include "plugin/PluginState.h"

#include <catch2/catch_test_macros.hpp>
#include <initializer_list>
#include <string>
#include <utility>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;

namespace
{

juce::ValueTree restoredWith(std::initializer_list<std::pair<juce::Identifier, juce::String>> values,
                             const int version = kCurrentStateVersion)
{
    juce::XmlElement saved("GuitarComposerState");
    saved.setAttribute("formatVersion", version);
    if (values.size() > 0)
    {
        auto* instrument = saved.createNewChildElement("Instrument");
        for (const auto& [id, value] : values)
        {
            instrument->setAttribute(id, value);
        }
    }
    const auto restored = restoreState(saved, nullptr, &testdata::shippedTunings());
    REQUIRE(restored.has_value());
    return *restored;
}

juce::ValueTree
restoredInstrument(const std::initializer_list<std::pair<juce::Identifier, juce::String>> values)
{
    return restoredWith(values).getChildWithName(ids::kInstrument);
}

} // namespace

TEST_CASE("a version 1 document gains the default instrument", "[state][instrument]")
{
    const auto restored = restoredWith({}, 1);
    CHECK(static_cast<int>(restored.getProperty(ids::kFormatVersion)) == kCurrentStateVersion);
    CHECK(restored.getChildWithName(ids::kInstrument).isEquivalentTo(makeDefaultInstrument()));
    CHECK(restored.getChildWithName(ids::kKnownShapes).isValid());
    CHECK(profileFrom(restored.getChildWithName(ids::kInstrument), &testdata::shippedTunings()) ==
          guitar::Profile{});
}

TEST_CASE("the default instrument is a standard-tuned guitar", "[state][instrument]")
{
    // ReSharper disable once CppUseStructuredBinding
    const auto profile = profileFrom(makeDefaultInstrument(), &testdata::shippedTunings());
    CHECK(profile.tuning == guitar::standardTuning());
    CHECK(profile.capo == 0);
    CHECK(profile.highestFret == 12);
    CHECK(profile.maxSpan == 4);
    CHECK(profile.maxFingers == 4);
    CHECK(profile.preferences == guitar::ShapePreferences{});
    CHECK_FALSE(static_cast<bool>(makeDefaultInstrument().getProperty(ids::kLeftHanded)));
}

TEST_CASE("a profile round-trips through the state tree", "[state][instrument]")
{
    guitar::Profile profile;
    profile.tuning = testdata::tuningNamed("dadgad");
    profile.capo = 3;
    profile.highestFret = 15;
    profile.maxSpan = 5;
    profile.maxFingers = 3;
    profile.preferences = guitar::ShapePreferences{
        .style = guitar::ShapeStyle::Barre,
        .region = guitar::FretRegion{.low = 5, .high = 9},
        .difficulties = guitar::DifficultySet::of({guitar::Difficulty::Easy, guitar::Difficulty::Hard}),
        .partialShapes = true};

    juce::ValueTree instrument(ids::kInstrument);
    storeProfile(instrument, profile);
    CHECK(profileFrom(instrument, &testdata::shippedTunings()) == profile);
}

TEST_CASE("a typed tuning is saved as its text", "[state][instrument]")
{
    guitar::Profile profile;
    profile.tuning = guitar::parseTuning("C2 G2 D3 G3 B3 E4").value();
    juce::ValueTree instrument(ids::kInstrument);
    storeProfile(instrument, profile);
    CHECK(instrument.getProperty(ids::kTuningId) == guitar::kCustomTuningId);
    CHECK(instrument.getProperty(ids::kCustomTuning) == "C2 G2 D3 G3 B3 E4");
    CHECK(profileFrom(instrument, &testdata::shippedTunings()).tuning == profile.tuning);
}

TEST_CASE("restoring state replaces instrument values out of range", "[state][instrument]")
{
    const auto defaults = makeDefaultInstrument();
    const std::initializer_list<std::pair<juce::Identifier, juce::String>> invalid{
        {ids::kTuningId, "lute"},
        {ids::kHighestFret, "0"},
        {ids::kHighestFret, juce::String(guitar::kFretLimit + 1)},
        {ids::kCapo, "-1"},
        {ids::kCapo, juce::String(guitar::kDefaultHighestFret)},
        {ids::kMaxSpan, juce::String(guitar::kMinSpan - 1)},
        {ids::kMaxSpan, juce::String(guitar::kMaxSpan + 1)},
        {ids::kMaxFingers, juce::String(guitar::kHandFingers + 1)},
        {ids::kLeftHanded, "maybe"},
        {ids::kShapeStyle, "jazz"},
        {ids::kDifficulties, "easy x"},
        {ids::kRegionLow, juce::String(guitar::kFretLimit + 1)},
        {ids::kPartialShapes, "2"},
        {ids::kDifficulties, ""},
    };
    for (const auto& [id, value] : invalid)
    {
        INFO(id.toString() << " = " << value);
        CHECK(restoredInstrument({{id, value}}).isEquivalentTo(defaults));
    }
    CHECK(restoredInstrument({{ids::kTuningId, guitar::kCustomTuningId}, {ids::kCustomTuning, "E2 A2 X3"}})
              .isEquivalentTo(defaults));
}

TEST_CASE("restoring state keeps valid instrument values", "[state][instrument]")
{
    const auto instrument = restoredInstrument({{ids::kTuningId, "open-g"},
                                                {ids::kHighestFret, "15"},
                                                {ids::kCapo, "14"},
                                                {ids::kRegionEnabled, "1"},
                                                {ids::kRegionLow, "9"},
                                                {ids::kRegionHigh, "4"}});
    const auto profile = profileFrom(instrument, &testdata::shippedTunings());
    CHECK(profile.tuning.id == "open-g");
    CHECK(profile.capo == 14);
    CHECK(profile.preferences.region == guitar::FretRegion{.low = 9, .high = guitar::kDefaultHighestFret});
}

TEST_CASE("restoring state without the tuning catalogue keeps the saved tuning", "[state][instrument]")
{
    juce::XmlElement saved("GuitarComposerState");
    saved.setAttribute("formatVersion", kCurrentStateVersion);
    saved.createNewChildElement("Instrument")->setAttribute(ids::kTuningId, "drop-d");
    const auto restored = restoreState(saved, nullptr, nullptr);
    REQUIRE(restored.has_value());
    CHECK(restored->getChildWithName(ids::kInstrument).getProperty(ids::kTuningId) == "drop-d");
}

TEST_CASE("known shapes are added once then removed and checked on restore", "[state][instrument]")
{
    const auto openC = guitar::ShapeKey::of(guitar::Shape{{-1, 3, 2, 0, 1, 0}}, guitar::standardTuning());
    juce::ValueTree known(ids::kKnownShapes);
    setShapeKnown(known, openC, true);
    setShapeKnown(known, openC, true);
    CHECK(known.getNumChildren() == 1);
    CHECK(knownShapesFrom(known) == guitar::KnownShapes{openC});
    setShapeKnown(known, openC, false);
    CHECK(knownShapesFrom(known).empty());

    juce::XmlElement saved("GuitarComposerState");
    saved.setAttribute("formatVersion", kCurrentStateVersion);
    auto* savedKnown = saved.createNewChildElement("KnownShapes");
    savedKnown->createNewChildElement("Shape")->setAttribute("key", juce::String(openC.toString()));
    savedKnown->createNewChildElement("Shape")->setAttribute("key", "nonsense");
    const auto restored = restoreState(saved, nullptr, &testdata::shippedTunings());
    REQUIRE(restored.has_value());
    CHECK(knownShapesFrom(restored->getChildWithName(ids::kKnownShapes)) == guitar::KnownShapes{openC});
    CHECK(restored->getChildWithName(ids::kKnownShapes).getNumChildren() == 1);
}
