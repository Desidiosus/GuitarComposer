// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/InstrumentState.h"

#include "StateTestData.h"
#include "plugin/state/SavedProject.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <utility>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;

namespace
{

SavedProject restoredWith(std::initializer_list<std::pair<juce::Identifier, juce::String>> values,
                          const std::int32_t version = kCurrentFormatVersion)
{
    auto saved = testdata::emptyProjectXml(version);
    if (values.size() > 0)
    {
        auto* instrument = saved.createNewChildElement("Instrument");
        for (const auto& [id, value] : values)
        {
            instrument->setAttribute(id, value);
        }
    }
    return testdata::restoredFrom(saved);
}

SongInstrument restoredInstrument(const std::initializer_list<std::pair<juce::Identifier, juce::String>> values)
{
    return restoredWith(values).settings.instrument;
}

guitar::Profile songProfile(const SongInstrument& instrument)
{
    return profileFrom(instrument, HandSettings{});
}

} // namespace

TEST_CASE("a version 1 document gains the default instrument", "[state][instrument]")
{
    const auto restored = restoredWith({}, 1);
    CHECK(restored.settings.instrument == SongInstrument{});
    CHECK(songProfile(restored.settings.instrument) == guitar::Profile{});
}

TEST_CASE("the default instrument is a standard-tuned guitar", "[state][instrument]")
{
    const auto profile = songProfile(SongInstrument{});
    CHECK(profile.tuning == guitar::standardTuning());
    CHECK(profile.capo == 0);
}

TEST_CASE("tuning and capo round-trip through the state tree", "[state][instrument]")
{
    const auto instrument = SongInstrument{}.withTuning(testdata::tuningNamed("dadgad")).withCapo(3);
    CHECK(restoreInstrument(instrumentTree(instrument), testdata::shippedTunings()) == instrument);
}

TEST_CASE("a typed tuning is saved as its text", "[state][instrument]")
{
    const auto typed = guitar::parseTuning("C2 G2 D3 G3 B3 E4").value();
    const auto instrument = instrumentTree(SongInstrument{}.withTuning(typed));
    CHECK(instrument.getProperty(ids::kTuningId) == guitar::kCustomTuningId);
    CHECK(instrument.getProperty(ids::kCustomTuning) == "C2 G2 D3 G3 B3 E4");
    CHECK(restoreInstrument(instrument, testdata::shippedTunings()).tuning() == typed);
}

TEST_CASE("a lower highest fret clamps the capo without saving it", "[state][instrument]")
{
    const auto instrument = SongInstrument{}.withCapo(7);
    constexpr HandSettings kHand{.highestFret = 5};
    CHECK(profileFrom(instrument, kHand).capo == 4);
    CHECK(songProfile(instrument).capo == 7);
}

TEST_CASE("restoring a project replaces instrument values out of range", "[state][instrument]")
{
    const SongInstrument defaults;
    const std::initializer_list<std::pair<juce::Identifier, juce::String>> invalid{
        {ids::kTuningId, "lute"},
        {ids::kCapo, "-1"},
        {ids::kCapo, juce::String(guitar::kFretLimit)},
        {ids::kCapo, "three"},
    };
    for (const auto& [id, value] : invalid)
    {
        INFO(id.toString() << " = " << value);
        CHECK(restoredInstrument({{id, value}}) == defaults);
    }
    CHECK(restoredInstrument({{ids::kTuningId, guitar::kCustomTuningId}, {ids::kCustomTuning, "E2 A2 X3"}}) ==
          defaults);
}

TEST_CASE("restoring a project keeps valid instrument values", "[state][instrument]")
{
    const auto instrument = restoredInstrument({{ids::kTuningId, "open-g"}, {ids::kCapo, juce::String(kHighestCapo)}});
    CHECK(instrument.tuning().id == "open-g");
    CHECK(instrument.capo() == kHighestCapo);
}

TEST_CASE("the capo goes no higher than the 12th fret", "[state][instrument]")
{
    CHECK(SongInstrument{}.withCapo(kHighestCapo + 1).capo() == kHighestCapo);
}

TEST_CASE("a chosen capo replaces the current one", "[state][instrument]")
{
    CHECK(SongInstrument{}.withCapo(10).withCapo(7).capo() == 7);
}

TEST_CASE("a chosen guitar tuning replaces the current one", "[state][instrument]")
{
    const auto dadgad = testdata::tuningNamed("dadgad");
    CHECK(SongInstrument{}.withTuning(dadgad).tuning() == dadgad);
}

TEST_CASE("choosing a four string tuning keeps the current one", "[state][instrument]")
{
    const auto instrument = SongInstrument{}.withTuning(testdata::tuningNamed("dadgad")).withCapo(3);
    CHECK(instrument.withTuning(testdata::tuningNamed("bass-4")) == instrument);
}

TEST_CASE("a saved capo above the 12th fret comes back as the 12th", "[state][instrument]")
{
    CHECK(restoredInstrument({{ids::kCapo, "20"}}).capo() == kHighestCapo);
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
    CHECK(restoredInstrument({{ids::kTuningId, "bass-4"}}) == SongInstrument{});
}

TEST_CASE("a saved custom ukulele tuning loads as standard tuning", "[state][instrument]")
{
    CHECK(restoredInstrument({{ids::kTuningId, guitar::kCustomTuningId}, {ids::kCustomTuning, "G4 C4 E4 A4"}}) ==
          SongInstrument{});
}

TEST_CASE("the text for a tuning has the capo only when there is one", "[instrument]")
{
    CHECK(tuningAndCapoText(guitar::standardTuning(), 0) == "Standard");
    CHECK(tuningAndCapoText(guitar::standardTuning(), 2) == "Standard, capo 2");
}
