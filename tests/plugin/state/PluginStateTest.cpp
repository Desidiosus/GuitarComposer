// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/PluginState.h"

#include "SketchTestData.h"
#include "StateTestData.h"
#include "plugin/sketch/ScaleColour.h"
#include "plugin/state/InstrumentState.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>

using namespace guitarcomposer::plugin;

namespace
{

constexpr std::int32_t kVersionBeforeUserSettings = 2;
constexpr std::uint64_t kSavedSectionId = 1234;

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
    CHECK_FALSE(
        restoreState(juce::XmlElement("SomethingElse"), testdata::shippedTunings(), testdata::shippedCatalogue())
            .has_value());

    CHECK_FALSE(restoreState(testdata::savedState(kCurrentStateVersion + 1), testdata::shippedTunings(),
                             testdata::shippedCatalogue())
                    .has_value());

    const juce::XmlElement unversioned("GuitarComposerState");
    CHECK_FALSE(restoreState(unversioned, testdata::shippedTunings(), testdata::shippedCatalogue()).has_value());
}

TEST_CASE("restoring state keeps values and fills in missing sections", "[state]")
{
    auto saved = testdata::savedState(kCurrentStateVersion);
    saved.setAttribute("previewSound", 0);

    const auto restored = testdata::restoredFrom(saved);
    CHECK_FALSE(restored.previewSound);
    CHECK(restored.instrument == SongInstrument{});
    CHECK(restored.sketch == guitarcomposer::sketch::Sketch{});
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

TEST_CASE("the sketch round-trips through the saved state", "[state]")
{
    PluginState state;
    state.sketch.sections.front().name = "Verse";
    CHECK(testdata::restoredFrom(*stateXml(state)).sketch == state.sketch);
}

TEST_CASE("the open section loads back open", "[state]")
{
    PluginState state;
    state.sketch = testdata::withSectionIds({.sections = {{.name = "A"}, {.name = "B"}, {.name = "C"}}});
    state.openSection = state.sketch.sections[1].id;

    const auto restored = testdata::restoredFrom(*stateXml(state));

    CHECK(restored.openSection == restored.sketch.sections[1].id);
}

TEST_CASE("every scale colour loads back", "[state]")
{
    for (const auto colour : kScaleColours)
    {
        PluginState state;
        state.scaleColour = colour;

        CHECK(testdata::restoredFrom(*stateXml(state)).scaleColour == colour);
    }
}

TEST_CASE("triads is not saved as a scale colour", "[state]")
{
    CHECK_FALSE(stateXml(PluginState{})->hasAttribute("scaleColour"));
}

TEST_CASE("the section loop round-trips through the saved state", "[state]")
{
    PluginState state;
    state.loopSection = true;

    CHECK(testdata::restoredFrom(*stateXml(state)).loopSection);
}

TEST_CASE("a section that plays once saves no loop attribute", "[state]")
{
    CHECK_FALSE(stateXml(PluginState{})->hasAttribute("loopSection"));
}

TEST_CASE("an unknown or missing scale colour loads as triads", "[state]")
{
    auto unknown = testdata::savedState(kCurrentStateVersion);
    unknown.setAttribute("scaleColour", "purple");

    CHECK(testdata::restoredFrom(unknown).scaleColour == ScaleColour::Triads);
    CHECK(testdata::restoredFrom(testdata::savedState(kCurrentStateVersion)).scaleColour == ScaleColour::Triads);
}

TEST_CASE("saving keeps the stored XML layout", "[state]")
{
    PluginState state;
    state.instrument =
        SongInstrument{}.withTuning(guitarcomposer::guitar::parseTuning("C2 G2 D3 G3 B3 E4").value()).withCapo(3);
    state.previewSound = false;
    state.sketch.sections.front().id = guitarcomposer::sketch::SectionId{kSavedSectionId};
    state.openSection = state.sketch.sections.front().id;
    state.scaleColour = ScaleColour::SecondInversion;
    CHECK(stateXml(state)->toString(juce::XmlElement::TextFormat().singleLine().withoutHeader()) ==
          R"(<GuitarComposerState formatVersion="4" previewSound="0" openSection="00000000000004d2")"
          R"( scaleColour="second-inversion">)"
          R"(<Instrument tuningId="custom" customTuning="C2 G2 D3 G3 B3 E4" capo="3"/>)"
          R"(<Sketch><Section id="00000000000004d2" name="Section 1"/></Sketch></GuitarComposerState>)");
}
