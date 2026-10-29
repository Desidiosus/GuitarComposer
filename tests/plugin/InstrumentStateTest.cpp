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
    const auto restored = restoreState(saved, testdata::shippedTunings());
    REQUIRE(restored.has_value());
    return *restored;
}

juce::ValueTree
restoredInstrument(const std::initializer_list<std::pair<juce::Identifier, juce::String>> values)
{
    return restoredWith(values).getChildWithName(ids::kInstrument);
}

guitar::Profile songProfile(const juce::ValueTree& instrument)
{
    return profileFrom(instrument, HandSettings{}, testdata::shippedTunings());
}

} // namespace

TEST_CASE("a version 1 document gains the default instrument", "[state][instrument]")
{
    const auto restored = restoredWith({}, 1);
    CHECK(static_cast<int>(restored.getProperty(ids::kFormatVersion)) == kCurrentStateVersion);
    CHECK(restored.getChildWithName(ids::kInstrument).isEquivalentTo(makeDefaultInstrument()));
    CHECK(songProfile(restored.getChildWithName(ids::kInstrument)) == guitar::Profile{});
}

TEST_CASE("the default instrument is a standard-tuned guitar", "[state][instrument]")
{
    const auto profile = songProfile(makeDefaultInstrument());
    CHECK(profile.tuning == guitar::standardTuning());
    CHECK(profile.capo == 0);
}

TEST_CASE("tuning and capo round-trip through the state tree", "[state][instrument]")
{
    auto instrument = makeDefaultInstrument();
    const auto before = songProfile(instrument);
    auto after = before;
    after.tuning = testdata::tuningNamed("dadgad");
    after.capo = 3;
    storeSongChanges(instrument, before, after);
    CHECK(songProfile(instrument) == after);
}

TEST_CASE("a typed tuning is saved as its text", "[state][instrument]")
{
    auto instrument = makeDefaultInstrument();
    const auto before = songProfile(instrument);
    auto after = before;
    after.tuning = guitar::parseTuning("C2 G2 D3 G3 B3 E4").value();
    storeSongChanges(instrument, before, after);
    CHECK(instrument.getProperty(ids::kTuningId) == guitar::kCustomTuningId);
    CHECK(instrument.getProperty(ids::kCustomTuning) == "C2 G2 D3 G3 B3 E4");
    CHECK(songProfile(instrument).tuning == after.tuning);
}

TEST_CASE("a lower highest fret never changes the saved capo", "[state][instrument]")
{
    auto instrument = makeDefaultInstrument();
    instrument.setProperty(ids::kCapo, 7, nullptr);
    HandSettings hand;
    hand.highestFret = 5;
    const auto before = profileFrom(instrument, hand, testdata::shippedTunings());
    CHECK(before.capo == 4);
    auto after = before;
    after.maxSpan = guitar::kMinSpan;
    storeSongChanges(instrument, before, after);
    CHECK(static_cast<int>(instrument.getProperty(ids::kCapo)) == 7);
    CHECK(songProfile(instrument).capo == 7);
}

TEST_CASE("a chosen capo is saved even when it matches the clamped one", "[state][instrument]")
{
    auto instrument = makeDefaultInstrument();
    instrument.setProperty(ids::kCapo, 10, nullptr);
    storeCapo(instrument, 7);
    CHECK(songProfile(instrument).capo == 7);
}

TEST_CASE("restoring state replaces instrument values out of range", "[state][instrument]")
{
    const auto defaults = makeDefaultInstrument();
    const std::initializer_list<std::pair<juce::Identifier, juce::String>> invalid{
        {ids::kTuningId, "lute"},
        {ids::kCapo, "-1"},
        {ids::kCapo, juce::String(guitar::kFretLimit)},
        {ids::kCapo, "three"},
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
    const auto instrument =
        restoredInstrument({{ids::kTuningId, "open-g"}, {ids::kCapo, juce::String(kHighestCapo)}});
    CHECK(instrument.getProperty(ids::kTuningId) == "open-g");
    CHECK(static_cast<int>(instrument.getProperty(ids::kCapo)) == kHighestCapo);
}
