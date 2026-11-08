// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/PluginState.h"

#include "GuitarTestData.h"
#include "plugin/lab/LabSettings.h"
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
    const auto state = makeDefaultState();
    CHECK(state.hasType(ids::kState));
    CHECK(static_cast<std::int32_t>(state.getProperty(ids::kFormatVersion)) == kCurrentStateVersion);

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
    saved.setAttribute("formatVersion", kVersionBeforeUserSettings);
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
}

TEST_CASE("restoring an older state keeps only what belongs to the song", "[state]")
{
    juce::XmlElement saved("GuitarComposerState");
    saved.setAttribute("formatVersion", kVersionBeforeUserSettings);
    saved.setAttribute("previewSound", "0");
    saved.createNewChildElement("Preferences")->setAttribute("symbolStyle", "jazz");
    saved.createNewChildElement("KnownShapes");
    auto* instrument = saved.createNewChildElement("Instrument");
    instrument->setAttribute("capo", "3");
    instrument->setAttribute("leftHanded", "1");
    instrument->setAttribute("maxSpan", "5");
    const auto restored = restoreState(saved, testdata::shippedTunings());
    REQUIRE(restored.has_value());
    CHECK_FALSE(static_cast<bool>(restored->getProperty("previewSound")));
    CHECK(restored->getNumChildren() == 1);
    const auto restoredInstrument = restored->getChildWithName(ids::kInstrument);
    CHECK(static_cast<std::int32_t>(restoredInstrument.getProperty(ids::kCapo)) == 3);
    CHECK_FALSE(restoredInstrument.hasProperty("leftHanded"));
    CHECK_FALSE(restoredInstrument.hasProperty("maxSpan"));
}
