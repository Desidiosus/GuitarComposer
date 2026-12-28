// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/PluginState.h"

#include "SessionTestData.h"
#include "StateTestData.h"
#include "engine/theory/Constants.h"
#include "plugin/audio/TransportText.h"
#include "plugin/chords/ScaleChordType.h"
#include "plugin/state/InstrumentState.h"
#include "plugin/state/SessionState.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstdint>
#include <vector>

using namespace guitarcomposer::plugin;
using Catch::Matchers::WithinAbs;

namespace
{

constexpr std::int32_t kVersionBeforeUserSettings = 2;
constexpr std::uint64_t kSavedSectionId = 1234;
constexpr double kTolerance = 1e-9;
constexpr double kTypedBpm = 92.5;
constexpr double kBeatPastLongestSection = 10000.0;
constexpr guitarcomposer::theory::TimeSignature kSevenEight{.startBeats = 0.0, .numerator = 7, .denominator = 8};

void checkDefaultTransport(const PluginState& state)
{
    CHECK(state.playbackSettings.followHost);
    CHECK_THAT(state.playbackSettings.internalBpm, WithinAbs(kDefaultInternalBpm, kTolerance));
    CHECK(state.playbackSettings.internalSignature == guitarcomposer::theory::TimeSignature{});
}

juce::XmlElement& savedRecordingIn(const juce::XmlElement& saved)
{
    return *saved.getChildByName(ids::session::kSession)->getChildByName(ids::session::kRecording);
}

} // namespace

TEST_CASE("a new project starts with one section that has an id", "[state]")
{
    const auto state = newProjectState();

    REQUIRE(state.session.sections.size() == 1);
    CHECK(state.session.sections.front().id != guitarcomposer::session::SectionId{});
}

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
    CHECK_FALSE(restored.playbackSettings.previewSound);
    CHECK(restored.instrument == SongInstrument{});
    CHECK(restored.session == guitarcomposer::session::Session{});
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
    CHECK_FALSE(restored.playbackSettings.previewSound);
    CHECK(restored.instrument.capo() == 3);
}

TEST_CASE("the session round-trips through the saved state", "[state]")
{
    PluginState state;
    state.session.sections.front().name = "Verse";
    CHECK(testdata::restoredFrom(*stateXml(state)).session == state.session);
}

TEST_CASE("the current section loads back as current", "[state]")
{
    PluginState state;
    state.session = testdata::withSectionIds({.sections = {{.name = "A"}, {.name = "B"}, {.name = "C"}}});
    state.currentSectionId = state.session.sections[1].id;

    const auto restored = testdata::restoredFrom(*stateXml(state));

    CHECK(restored.currentSectionId == restored.session.sections[1].id);
}

TEST_CASE("every scale chord type loads back", "[state]")
{
    for (const auto chordType : kScaleChordTypes)
    {
        PluginState state;
        state.scaleChordType = chordType;

        CHECK(testdata::restoredFrom(*stateXml(state)).scaleChordType == chordType);
    }
}

TEST_CASE("triads is not saved as a scale chord type", "[state]")
{
    CHECK_FALSE(stateXml(PluginState{})->hasAttribute("scaleChordType"));
}

TEST_CASE("the scale ranking sections load back", "[state]")
{
    PluginState state;
    state.session = testdata::withSectionIds({.sections = {{.name = "A"}, {.name = "B"}, {.name = "C"}}});
    state.scaleRankingSections = {state.session.sections[2].id, state.session.sections[0].id};

    CHECK(testdata::restoredFrom(*stateXml(state)).scaleRankingSections == state.scaleRankingSections);
}

TEST_CASE("a deleted section is left out of the loaded scale ranking", "[state]")
{
    PluginState state;
    state.session = testdata::withSectionIds({.sections = {{.name = "A"}, {.name = "B"}, {.name = "C"}}});
    state.scaleRankingSections = {state.session.sections[0].id, state.session.sections[1].id};
    const auto kept = state.session.sections[0].id;
    state.session.sections.erase(state.session.sections.begin() + 1);

    CHECK(testdata::restoredFrom(*stateXml(state)).scaleRankingSections == std::vector{kept});
}

TEST_CASE("a state without a scale ranking ranks by every section", "[state]")
{
    CHECK(testdata::restoredFrom(testdata::savedState(kCurrentStateVersion)).scaleRankingSections.empty());
}

TEST_CASE("the section loop round-trips through the saved state", "[state]")
{
    PluginState state;
    state.playbackSettings.loopSection = true;

    CHECK(testdata::restoredFrom(*stateXml(state)).playbackSettings.loopSection);
}

TEST_CASE("a section that plays once saves no loop attribute", "[state]")
{
    CHECK_FALSE(stateXml(PluginState{})->hasAttribute("loopSection"));
}

TEST_CASE("an unknown or missing scale chord type loads as triads", "[state]")
{
    auto unknown = testdata::savedState(kCurrentStateVersion);
    unknown.setAttribute("scaleChordType", "purple");

    CHECK(testdata::restoredFrom(unknown).scaleChordType == ScaleChordType::Triads);
    CHECK(testdata::restoredFrom(testdata::savedState(kCurrentStateVersion)).scaleChordType == ScaleChordType::Triads);
}

TEST_CASE("saving keeps the stored XML layout", "[state]")
{
    PluginState state;
    state.instrument =
        SongInstrument{}.withTuning(guitarcomposer::guitar::parseTuning("C2 G2 D3 G3 B3 E4").value()).withCapo(3);
    state.playbackSettings.previewSound = false;
    state.session.sections.front().id = guitarcomposer::session::SectionId{kSavedSectionId};
    state.currentSectionId = state.session.sections.front().id;
    state.scaleChordType = ScaleChordType::SecondInversion;
    state.scaleRankingSections = {state.currentSectionId};
    CHECK(stateXml(state)->toString(juce::XmlElement::TextFormat().singleLine().withoutHeader()) ==
          R"(<GuitarComposerState formatVersion="4" previewSound="0" currentSection="00000000000004d2")"
          R"( scaleChordType="second-inversion" scaleRankingSections="00000000000004d2">)"
          R"(<Instrument tuningId="custom" customTuning="C2 G2 D3 G3 B3 E4" capo="3"/>)"
          R"(<Session><Section id="00000000000004d2" name="Section 1"/></Session></GuitarComposerState>)");
}

TEST_CASE("Follow host off and the internal tempo and meter survive a save", "[state]")
{
    PluginState state;
    state.playbackSettings.followHost = false;
    state.playbackSettings.internalBpm = kTypedBpm;
    state.playbackSettings.internalSignature = kSevenEight;

    const auto restored = testdata::restoredFrom(*stateXml(state));

    CHECK_FALSE(restored.playbackSettings.followHost);
    CHECK_THAT(restored.playbackSettings.internalBpm, WithinAbs(kTypedBpm, kTolerance));
    CHECK(restored.playbackSettings.internalSignature == kSevenEight);
}

TEST_CASE("a section past bar 64 in the song's time signature opens with every chord", "[state]")
{
    PluginState state;
    state.playbackSettings.followHost = false;
    state.playbackSettings.internalSignature = kSevenEight;
    state.session.sections.front().slots.assign(testdata::kBarsInFullSection + 1,
                                                testdata::slot("Em", testdata::kCommonTimeBarBeats));

    CHECK(testdata::restoredFrom(*stateXml(state)).session == state.session);
}

TEST_CASE("default transport settings save no attributes", "[state]")
{
    const auto xml = stateXml(PluginState{});

    CHECK_FALSE(xml->hasAttribute("followHost"));
    CHECK_FALSE(xml->hasAttribute("internalTempo"));
    CHECK_FALSE(xml->hasAttribute("internalTimeSignature"));
}

TEST_CASE("an older project follows the host at 120 BPM in 4/4", "[state]")
{
    checkDefaultTransport(testdata::restoredFrom(testdata::savedState(kCurrentStateVersion)));
}

TEST_CASE("an invalid internal tempo or time signature loads as the default", "[state]")
{
    auto outOfRange = testdata::savedState(kCurrentStateVersion);
    outOfRange.setAttribute("internalTempo", "500");
    outOfRange.setAttribute("internalTimeSignature", "7/9");
    checkDefaultTransport(testdata::restoredFrom(outOfRange));

    auto junk = testdata::savedState(kCurrentStateVersion);
    junk.setAttribute("internalTempo", "fast");
    junk.setAttribute("followHost", "maybe");
    checkDefaultTransport(testdata::restoredFrom(junk));
}

TEST_CASE("a recording round-trips with its notes and time signatures", "[state]")
{
    PluginState state;
    state.recording = {
        .notes = {{.startBeats = 0.0,
                   .durationBeats = 1.5,
                   .note = 60,
                   .velocity = guitarcomposer::theory::kHighestMidiVelocity},
                  {.startBeats = kBeatPastLongestSection, .durationBeats = 0.75, .note = 64, .velocity = 40}},
        .meter = {.changes = {{.startBeats = 0.0, .numerator = 3},
                              {.startBeats = kBeatPastLongestSection, .numerator = 6, .denominator = 8}}}};

    CHECK(testdata::restoredFrom(*stateXml(state)).recording == state.recording);
}

TEST_CASE("a recording saved without time signatures is in 4/4", "[state]")
{
    PluginState state;
    state.recording = {.notes = {{.startBeats = 0.0, .durationBeats = 1.0, .note = 60}},
                       .meter = {.changes = {{.numerator = 3}}}};
    const auto saved = stateXml(state);
    auto& recordingXml = savedRecordingIn(*saved);
    recordingXml.removeChildElement(recordingXml.getChildByName(ids::session::kMeter), true);

    const auto restored = testdata::restoredFrom(*saved).recording;

    CHECK(restored.notes == state.recording.notes);
    CHECK(guitarcomposer::theory::signatureAt(restored.meter, 0.0) == guitarcomposer::theory::TimeSignature{});
}

TEST_CASE("a saved note with a value out of range is dropped", "[state]")
{
    const auto [attribute, value] = GENERATE(table<juce::Identifier, juce::String>({{ids::session::kNoteNumber, "-1"},
                                                                                    {ids::session::kNoteNumber, "128"},
                                                                                    {ids::session::kVelocity, "0"},
                                                                                    {ids::session::kVelocity, "128"},
                                                                                    {ids::session::kStart, "-1"},
                                                                                    {ids::session::kLength, "0"},
                                                                                    {ids::session::kLength, "-1"}}));
    PluginState state;
    state.recording.notes = {{.startBeats = 0.0, .durationBeats = 1.0, .note = 60, .velocity = 90},
                             {.startBeats = 1.0, .durationBeats = 1.0, .note = 62, .velocity = 90}};
    const auto saved = stateXml(state);
    savedRecordingIn(*saved).getChildByName(ids::session::kRecordedNote)->setAttribute(attribute, value);

    CHECK(testdata::restoredFrom(*saved).recording.notes == std::vector{state.recording.notes[1]});
}
