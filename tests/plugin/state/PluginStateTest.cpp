// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/PluginState.h"

#include "StateTestData.h"
#include "plugin/state/InstrumentState.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>

using namespace guitarcomposer::plugin;

namespace
{

constexpr std::int32_t kVersionBeforeUserSettings = 2;

} // namespace

TEST_CASE("the default state is versioned and never empty", "[state]")
{
    const auto xml = stateXml({});
    REQUIRE(xml != nullptr);
    CHECK(xml->hasTagName(ids::kState));
    CHECK(xml->getIntAttribute(ids::kFormatVersion) == kCurrentStateVersion);
    CHECK(xml->toString().isNotEmpty());
}

TEST_CASE("restoring state rejects foreign or newer documents", "[state]")
{
    CHECK_FALSE(restoreState(juce::XmlElement("SomethingElse"), testdata::shippedTunings()).has_value());

    CHECK_FALSE(restoreState(testdata::savedState(kCurrentStateVersion + 1), testdata::shippedTunings()).has_value());

    const juce::XmlElement unversioned("GuitarComposerState");
    CHECK_FALSE(restoreState(unversioned, testdata::shippedTunings()).has_value());
}

TEST_CASE("restoring state keeps values and fills in missing sections", "[state]")
{
    auto saved = testdata::savedState(kCurrentStateVersion);
    saved.setAttribute("previewSound", 0);

    const auto restored = testdata::restoredFrom(saved);
    CHECK_FALSE(restored.previewSound);
    CHECK(restored.instrument == SongInstrument{});
}

TEST_CASE("restoring an older state keeps its song values", "[state]")
{
    auto saved = testdata::savedState(kVersionBeforeUserSettings);
    saved.setAttribute("previewSound", "0");
    saved.createNewChildElement("Preferences")->setAttribute("symbolStyle", "jazz");
    saved.createNewChildElement("KnownShapes");
    auto* instrument = saved.createNewChildElement("Instrument");
    instrument->setAttribute("capo", "3");
    instrument->setAttribute("leftHanded", "1");
    instrument->setAttribute("maxSpan", "5");
    const auto restored = testdata::restoredFrom(saved);
    CHECK_FALSE(restored.previewSound);
    CHECK(restored.instrument.capo() == 3);
}
