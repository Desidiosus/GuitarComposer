// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/SavedProject.h"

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

void checkDefaultTransport(const SavedProject& project)
{
    CHECK(project.settings.playbackSettings.followHost);
    CHECK_THAT(project.settings.playbackSettings.internalBpm, WithinAbs(kDefaultInternalBpm, kTolerance));
    CHECK(project.settings.playbackSettings.internalSignature == guitarcomposer::theory::TimeSignature{});
}

juce::XmlElement& savedRecordingIn(const juce::XmlElement& saved)
{
    return *saved.getChildByName(ids::session::kSession)->getChildByName(ids::session::kRecording);
}

} // namespace

TEST_CASE("a new project starts with one section that has an id", "[state]")
{
    const auto project = newProject();

    REQUIRE(project.session.sections.size() == 1);
    CHECK(project.session.sections.front().id != guitarcomposer::session::SectionId{});
}

TEST_CASE("the default project is versioned and never empty", "[state]")
{
    const auto xml = projectXml({});
    REQUIRE(xml != nullptr);
    CHECK(xml->hasTagName(ids::kState));
    CHECK(xml->getIntAttribute(ids::kFormatVersion) == kCurrentFormatVersion);
    CHECK(xml->toString().isNotEmpty());
}

TEST_CASE("restoring a project rejects foreign or newer documents", "[state]")
{
    CHECK_FALSE(
        restoreProject(juce::XmlElement("SomethingElse"), testdata::shippedTunings(), testdata::shippedCatalogue())
            .has_value());

    CHECK_FALSE(restoreProject(testdata::emptyProjectXml(kCurrentFormatVersion + 1), testdata::shippedTunings(),
                               testdata::shippedCatalogue())
                    .has_value());

    const juce::XmlElement unversioned("GuitarComposerState");
    CHECK_FALSE(restoreProject(unversioned, testdata::shippedTunings(), testdata::shippedCatalogue()).has_value());
}

TEST_CASE("restoring a project keeps values and uses defaults for missing ones", "[state]")
{
    auto saved = testdata::emptyProjectXml(kCurrentFormatVersion);
    saved.setAttribute("previewSound", 0);

    const auto restored = testdata::restoredFrom(saved);
    CHECK_FALSE(restored.settings.playbackSettings.previewSound);
    CHECK(restored.settings.instrument == SongInstrument{});
    CHECK(restored.session == guitarcomposer::session::Session{});
}

TEST_CASE("restoring an older project keeps its song values", "[state]")
{
    auto saved = testdata::emptyProjectXml(kVersionBeforeUserSettings);
    saved.setAttribute("previewSound", "0");
    saved.createNewChildElement("Preferences")->setAttribute("symbolStyle", "jazz");
    saved.createNewChildElement("KnownShapes");
    auto* instrument = saved.createNewChildElement("Instrument");
    instrument->setAttribute("capo", "3");
    instrument->setAttribute("leftHanded", "1");
    instrument->setAttribute("maxSpan", "5");
    const auto restored = testdata::restoredFrom(saved);
    CHECK_FALSE(restored.settings.playbackSettings.previewSound);
    CHECK(restored.settings.instrument.capo() == 3);
}

TEST_CASE("the session round-trips through the saved project", "[state]")
{
    SavedProject project;
    project.session.sections.front().name = "Verse";
    CHECK(testdata::restoredFrom(*projectXml(project)).session == project.session);
}

TEST_CASE("the current section loads back as current", "[state]")
{
    SavedProject project;
    project.session = testdata::withSectionIds({.sections = {{.name = "A"}, {.name = "B"}, {.name = "C"}}});
    project.currentSectionId = project.session.sections[1].id;

    const auto restored = testdata::restoredFrom(*projectXml(project));

    CHECK(restored.currentSectionId == restored.session.sections[1].id);
}

TEST_CASE("every scale chord type loads back", "[state]")
{
    for (const auto chordType : kScaleChordTypes)
    {
        SavedProject project;
        project.settings.scaleChordType = chordType;

        CHECK(testdata::restoredFrom(*projectXml(project)).settings.scaleChordType == chordType);
    }
}

TEST_CASE("triads is not saved as a scale chord type", "[state]")
{
    CHECK_FALSE(projectXml(SavedProject{})->hasAttribute("scaleChordType"));
}

TEST_CASE("the scale ranking sections load back", "[state]")
{
    SavedProject project;
    project.session = testdata::withSectionIds({.sections = {{.name = "A"}, {.name = "B"}, {.name = "C"}}});
    project.settings.scaleRankingSections = {project.session.sections[2].id, project.session.sections[0].id};

    CHECK(testdata::restoredFrom(*projectXml(project)).settings.scaleRankingSections ==
          project.settings.scaleRankingSections);
}

TEST_CASE("a deleted section is left out of the loaded scale ranking", "[state]")
{
    SavedProject project;
    project.session = testdata::withSectionIds({.sections = {{.name = "A"}, {.name = "B"}, {.name = "C"}}});
    project.settings.scaleRankingSections = {project.session.sections[0].id, project.session.sections[1].id};
    const auto kept = project.session.sections[0].id;
    project.session.sections.erase(project.session.sections.begin() + 1);

    CHECK(testdata::restoredFrom(*projectXml(project)).settings.scaleRankingSections == std::vector{kept});
}

TEST_CASE("a project without a scale ranking ranks by every section", "[state]")
{
    CHECK(
        testdata::restoredFrom(testdata::emptyProjectXml(kCurrentFormatVersion)).settings.scaleRankingSections.empty());
}

TEST_CASE("the section loop round-trips through the saved project", "[state]")
{
    SavedProject project;
    project.settings.playbackSettings.loopSection = true;

    CHECK(testdata::restoredFrom(*projectXml(project)).settings.playbackSettings.loopSection);
}

TEST_CASE("a section that plays once saves no loop attribute", "[state]")
{
    CHECK_FALSE(projectXml(SavedProject{})->hasAttribute("loopSection"));
}

TEST_CASE("an unknown or missing scale chord type loads as triads", "[state]")
{
    auto unknown = testdata::emptyProjectXml(kCurrentFormatVersion);
    unknown.setAttribute("scaleChordType", "purple");

    CHECK(testdata::restoredFrom(unknown).settings.scaleChordType == ScaleChordType::Triads);
    CHECK(testdata::restoredFrom(testdata::emptyProjectXml(kCurrentFormatVersion)).settings.scaleChordType ==
          ScaleChordType::Triads);
}

TEST_CASE("saving keeps the stored XML layout", "[state]")
{
    SavedProject project;
    project.settings.instrument =
        SongInstrument{}.withTuning(guitarcomposer::guitar::parseTuning("C2 G2 D3 G3 B3 E4").value()).withCapo(3);
    project.settings.playbackSettings.previewSound = false;
    project.session.sections.front().id = guitarcomposer::session::SectionId{kSavedSectionId};
    project.currentSectionId = project.session.sections.front().id;
    project.settings.scaleChordType = ScaleChordType::SecondInversion;
    project.settings.scaleRankingSections = {project.currentSectionId};
    CHECK(projectXml(project)->toString(juce::XmlElement::TextFormat().singleLine().withoutHeader()) ==
          R"(<GuitarComposerState formatVersion="4" previewSound="0" currentSection="00000000000004d2")"
          R"( scaleChordType="second-inversion" scaleRankingSections="00000000000004d2">)"
          R"(<Instrument tuningId="custom" customTuning="C2 G2 D3 G3 B3 E4" capo="3"/>)"
          R"(<Session><Section id="00000000000004d2" name="Section 1"/></Session></GuitarComposerState>)");
}

TEST_CASE("Follow host off and the internal tempo and meter survive a save", "[state]")
{
    SavedProject project;
    project.settings.playbackSettings.followHost = false;
    project.settings.playbackSettings.internalBpm = kTypedBpm;
    project.settings.playbackSettings.internalSignature = kSevenEight;

    const auto restored = testdata::restoredFrom(*projectXml(project));

    CHECK_FALSE(restored.settings.playbackSettings.followHost);
    CHECK_THAT(restored.settings.playbackSettings.internalBpm, WithinAbs(kTypedBpm, kTolerance));
    CHECK(restored.settings.playbackSettings.internalSignature == kSevenEight);
}

TEST_CASE("a section past bar 64 in the song's time signature opens with every chord", "[state]")
{
    SavedProject project;
    project.settings.playbackSettings.followHost = false;
    project.settings.playbackSettings.internalSignature = kSevenEight;
    project.session.sections.front().slots.assign(testdata::kBarsInFullSection + 1,
                                                  testdata::slot("Em", testdata::kCommonTimeBarBeats));

    CHECK(testdata::restoredFrom(*projectXml(project)).session == project.session);
}

TEST_CASE("default transport settings save no attributes", "[state]")
{
    const auto xml = projectXml(SavedProject{});

    CHECK_FALSE(xml->hasAttribute("followHost"));
    CHECK_FALSE(xml->hasAttribute("internalTempo"));
    CHECK_FALSE(xml->hasAttribute("internalTimeSignature"));
}

TEST_CASE("an older project follows the host at 120 BPM in 4/4", "[state]")
{
    checkDefaultTransport(testdata::restoredFrom(testdata::emptyProjectXml(kCurrentFormatVersion)));
}

TEST_CASE("an invalid internal tempo or time signature loads as the default", "[state]")
{
    auto outOfRange = testdata::emptyProjectXml(kCurrentFormatVersion);
    outOfRange.setAttribute("internalTempo", "500");
    outOfRange.setAttribute("internalTimeSignature", "7/9");
    checkDefaultTransport(testdata::restoredFrom(outOfRange));

    auto junk = testdata::emptyProjectXml(kCurrentFormatVersion);
    junk.setAttribute("internalTempo", "fast");
    junk.setAttribute("followHost", "maybe");
    checkDefaultTransport(testdata::restoredFrom(junk));
}

TEST_CASE("a recording round-trips with its notes and time signatures", "[state]")
{
    SavedProject project;
    project.recording = {
        .notes = {{.startBeats = 0.0,
                   .durationBeats = 1.5,
                   .note = 60,
                   .velocity = guitarcomposer::theory::kHighestMidiVelocity},
                  {.startBeats = kBeatPastLongestSection, .durationBeats = 0.75, .note = 64, .velocity = 40}},
        .meter = {.changes = {{.startBeats = 0.0, .numerator = 3},
                              {.startBeats = kBeatPastLongestSection, .numerator = 6, .denominator = 8}}}};

    CHECK(testdata::restoredFrom(*projectXml(project)).recording == project.recording);
}

TEST_CASE("a recording saved without time signatures is in 4/4", "[state]")
{
    SavedProject project;
    project.recording = {.notes = {{.startBeats = 0.0, .durationBeats = 1.0, .note = 60}},
                         .meter = {.changes = {{.numerator = 3}}}};
    const auto saved = projectXml(project);
    auto& recordingXml = savedRecordingIn(*saved);
    recordingXml.removeChildElement(recordingXml.getChildByName(ids::session::kMeter), true);

    const auto restored = testdata::restoredFrom(*saved).recording;

    CHECK(restored.notes == project.recording.notes);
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
    SavedProject project;
    project.recording.notes = {{.startBeats = 0.0, .durationBeats = 1.0, .note = 60, .velocity = 90},
                               {.startBeats = 1.0, .durationBeats = 1.0, .note = 62, .velocity = 90}};
    const auto saved = projectXml(project);
    savedRecordingIn(*saved).getChildByName(ids::session::kRecordedNote)->setAttribute(attribute, value);

    CHECK(testdata::restoredFrom(*saved).recording.notes == std::vector{project.recording.notes[1]});
}
