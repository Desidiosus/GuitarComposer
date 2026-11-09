// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/InstrumentState.h"

#include "GuitarTestData.h"
#include "plugin/state/PluginState.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <utility>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;

namespace
{

juce::ValueTree restoredWith(std::initializer_list<std::pair<juce::Identifier, juce::String>> values,
                             const std::int32_t version = kCurrentStateVersion)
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

juce::ValueTree restoredInstrument(const std::initializer_list<std::pair<juce::Identifier, juce::String>> values)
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
    CHECK(static_cast<std::int32_t>(restored.getProperty(ids::kFormatVersion)) == kCurrentStateVersion);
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
    auto expected = songProfile(instrument);
    expected.tuning = testdata::tuningNamed("dadgad");
    expected.capo = 3;
    storeTuning(instrument, expected.tuning);
    storeCapo(instrument, expected.capo);
    CHECK(songProfile(instrument) == expected);
}

TEST_CASE("a typed tuning is saved as its text", "[state][instrument]")
{
    auto instrument = makeDefaultInstrument();
    const auto typed = guitar::parseTuning("C2 G2 D3 G3 B3 E4").value();
    storeTuning(instrument, typed);
    CHECK(instrument.getProperty(ids::kTuningId) == guitar::kCustomTuningId);
    CHECK(instrument.getProperty(ids::kCustomTuning) == "C2 G2 D3 G3 B3 E4");
    CHECK(songProfile(instrument).tuning == typed);
}

TEST_CASE("a lower highest fret clamps the capo without saving it", "[state][instrument]")
{
    auto instrument = makeDefaultInstrument();
    instrument.setProperty(ids::kCapo, 7, nullptr);
    constexpr HandSettings kHand{.highestFret = 5};
    CHECK(profileFrom(instrument, kHand, testdata::shippedTunings()).capo == 4);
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
    const auto instrument = restoredInstrument({{ids::kTuningId, "open-g"}, {ids::kCapo, juce::String(kHighestCapo)}});
    CHECK(instrument.getProperty(ids::kTuningId) == "open-g");
    CHECK(static_cast<std::int32_t>(instrument.getProperty(ids::kCapo)) == kHighestCapo);
}

TEST_CASE("the capo goes no higher than the 12th fret", "[state][instrument]")
{
    auto instrument = makeDefaultInstrument();
    storeCapo(instrument, kHighestCapo + 1);
    CHECK(static_cast<std::int32_t>(instrument.getProperty(ids::kCapo)) == kHighestCapo);
}

TEST_CASE("a saved capo above the 12th fret comes back as the 12th", "[state][instrument]")
{
    const auto instrument = restoredInstrument({{ids::kCapo, "20"}});
    CHECK(static_cast<std::int32_t>(instrument.getProperty(ids::kCapo)) == kHighestCapo);
}

TEST_CASE("the capo menu stops one below the highest shape fret", "[state][instrument]")
{
    CHECK(highestCapoBelow(10) == 9);
}

TEST_CASE("the capo menu stops at the 12th fret", "[state][instrument]")
{
    CHECK(highestCapoBelow(guitar::kFretLimit) == kHighestCapo);
}

TEST_CASE("a saved four string tuning loads as standard tuning", "[state][instrument]")
{
    CHECK(restoredInstrument({{ids::kTuningId, "bass-4"}}).isEquivalentTo(makeDefaultInstrument()));
}

TEST_CASE("a saved custom ukulele tuning loads as standard tuning", "[state][instrument]")
{
    CHECK(restoredInstrument({{ids::kTuningId, guitar::kCustomTuningId}, {ids::kCustomTuning, "G4 C4 E4 A4"}})
              .isEquivalentTo(makeDefaultInstrument()));
}
