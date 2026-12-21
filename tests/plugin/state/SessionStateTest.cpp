// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/SessionState.h"

#include "SessionTestData.h"
#include "engine/analysis/NoteEvent.h"
#include "engine/guitar/Voicing.h"
#include "engine/guitar/shapes/Shape.h"
#include "engine/theory/Constants.h"
#include "engine/theory/pitch/Interval.h"
#include "plugin/state/StateValues.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace guitarcomposer::session;
using namespace guitarcomposer::progression;
using namespace testdata;

namespace
{

constexpr double kHalfBar = 2.0;
constexpr std::int32_t kThreePasses = 3;
constexpr std::uint64_t kSavedSectionId = 1234;

Session roundTrip(const Session& session)
{
    return restoreSession(sessionTree(session), shippedCatalogue());
}

Session restored(const juce::ValueTree& tree)
{
    return restoreSession(tree, shippedCatalogue());
}

progression::Chord shaped(const std::string_view symbol, const guitar::Shape& shape)
{
    auto chord = chordNamed(symbol);
    chord.shape = shape;
    return chord;
}

Session oneSection(Section section)
{
    return {.sections = {std::move(section)}};
}

juce::ValueTree firstSection(const juce::ValueTree& tree)
{
    return tree.getChildWithName(ids::session::kSection);
}

juce::ValueTree slotAt(const juce::ValueTree& tree, const std::size_t index)
{
    const auto slots = childrenOfType(firstSection(tree), ids::session::kSlot);
    return index < slots.size() ? slots[index] : juce::ValueTree{};
}

progression::Chord unnamed(const std::string_view symbol)
{
    auto chord = chordNamed(symbol);
    chord.name.reset();
    return chord;
}

juce::ValueTree chordAt(const juce::ValueTree& tree, const std::size_t index)
{
    return slotAt(tree, index).getChildWithName(ids::session::kChord);
}

juce::ValueTree chordNameAt(const juce::ValueTree& tree, const std::size_t index)
{
    return chordAt(tree, index).getChildWithName(ids::session::kChordName);
}

Section repeatedSection()
{
    return withRepeat(fourChords(),
                      Repeat{.startSlot = 1, .bodySlotCount = 1, .passCount = 2, .firstEndingSlotCount = 1});
}

} // namespace

TEST_CASE("a session with every field saves and loads back equal", "[session-state]")
{
    const Section verse{
        .name = "Verse",
        .role = SectionRole::PreChorus,
        .moods = {"dark", "calm"},
        .meter = theory::Meter{.changes = {{.startBeats = 0.0, .numerator = 6, .denominator = 8}}},
        .slots = {{.chord = shaped("Em", guitar::Shape{{0, 2, 2, 0, 0, 0}}), .lengthBeats = kCommonTimeBarBeats},
                  slot("C/E", kHalfBar),
                  noChord(kHalfBar),
                  {.chord = shaped("Bm", guitar::Shape{{guitar::kMutedString, 2, 4, 4, 3, 2}}),
                   .lengthBeats = kCommonTimeBarBeats},
                  slot("D", kCommonTimeBarBeats)},
        .repeat = Repeat{.startSlot = 0, .bodySlotCount = 2, .passCount = kThreePasses, .firstEndingSlotCount = 1}};
    const Session session{.scale = key(theory::Letter::E, theory::kNatural, "aeolian"),
                          .sections = {verse, {.name = "Chorus", .slots = {slot("G", kCommonTimeBarBeats)}}}};

    CHECK(roundTrip(session) == session);
}

TEST_CASE("a new session saves and loads back as a new session", "[session-state]")
{
    CHECK(roundTrip(Session{}) == Session{});
}

TEST_CASE("section ids save and load back", "[session-state]")
{
    const auto session = withSectionIds({.sections = {{.name = "Verse"}, {.name = "Chorus"}}});

    const auto loaded = roundTrip(session);

    CHECK(loaded.sections[0].id == session.sections[0].id);
    CHECK(loaded.sections[1].id == session.sections[1].id);
}

TEST_CASE("an id with text after the number loads as a new id", "[session-state]")
{
    auto tree = sessionTree(oneSection({.name = "Verse"}));
    firstSection(tree).setProperty(ids::session::kId, sectionIdText(SectionId{kSavedSectionId}) + " old", nullptr);

    CHECK(restored(tree).sections.front().id != SectionId{kSavedSectionId});
}

TEST_CASE("a saved id of zero loads with a new id", "[session-state]")
{
    auto tree = sessionTree(oneSection({.name = "Verse"}));
    firstSection(tree).setProperty(ids::session::kId, sectionIdText(SectionId{}), nullptr);

    CHECK(restored(tree).sections.front().id != SectionId{});
}

TEST_CASE("a section repeating an earlier id loads with a new id", "[session-state]")
{
    const auto session = withSectionIds({.sections = {{.name = "Verse"}, {.name = "Chorus"}}});
    auto tree = sessionTree(session);
    childrenOfType(tree, ids::session::kSection)[1].setProperty(ids::session::kId,
                                                                sectionIdText(session.sections[0].id), nullptr);

    const auto loaded = restored(tree);

    CHECK(loaded.sections[0].id == session.sections[0].id);
    CHECK(loaded.sections[1].id != session.sections[0].id);
}

TEST_CASE("every catalogue chord on every root loads back equal", "[session-state]")
{
    const std::vector roots{
        theory::Note(theory::Letter::C, theory::kNatural), theory::Note(theory::Letter::F, theory::kSharp),
        theory::Note(theory::Letter::B, theory::kFlat), theory::Note(theory::Letter::B, theory::kSharp),
        theory::Note(theory::Letter::F, theory::kDoubleFlat)};
    for (const auto& quality : shippedCatalogue().qualities())
    {
        for (const auto root : roots)
        {
            for (const auto bass : {std::optional<theory::Note>{}, std::optional(transpose(root, theory::kMajorThird))})
            {
                const theory::Chord chord(root, quality.formula, bass);
                const progression::Chord saved{.midiNotes = guitar::blockVoicing(chord), .name = chord};
                const auto session =
                    oneSection({.name = "Verse", .slots = {{.chord = saved, .lengthBeats = kCommonTimeBarBeats}}});
                CHECK(roundTrip(session) == session);
            }
        }
    }
}

TEST_CASE("slot lengths load back exactly", "[session-state]")
{
    const auto session = oneSection({.name = "Verse", .slots = {noChord(0.1 + 0.2), noChord(1.0 / 3.0)}});

    CHECK(roundTrip(session) == session);
}

TEST_CASE("a missing session loads as a new session", "[session-state]")
{
    CHECK(restored(juce::ValueTree{}) == Session{});
}

TEST_CASE("a chord without readable notes loads as no chord", "[session-state]")
{
    for (const char* notes : {"", "abc", "128", "60 -1", "48 48 48 48 48 48 48 48 48", "64 60"})
    {
        auto tree = sessionTree(oneSection({.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kHalfBar)}}));
        chordAt(tree, 1).setProperty(ids::session::kNotes, notes, nullptr);

        CHECK(restored(tree).sections.front().slots == std::vector{slot("Em", kCommonTimeBarBeats), noChord(kHalfBar)});
    }
}

TEST_CASE("a name that disagrees with the notes is dropped", "[session-state]")
{
    const auto tree = sessionTree(oneSection({.slots = {slot("Em", kCommonTimeBarBeats)}}));
    chordNameAt(tree, 0).setProperty(ids::session::kRoot, "D", nullptr);

    CHECK(restored(tree).sections.front().slots.front().chord == unnamed("Em"));
}

TEST_CASE("a name that cannot be read is dropped and the chord kept", "[session-state]")
{
    for (const auto& [id, value] : {std::pair{ids::session::kIntervals, ""}, std::pair{ids::session::kRoot, "H"}})
    {
        auto tree = sessionTree(oneSection({.slots = {slot("Em", kCommonTimeBarBeats)}}));
        chordNameAt(tree, 0).setProperty(id, value, nullptr);

        CHECK(restored(tree).sections.front().slots.front().chord == unnamed("Em"));
    }
}

TEST_CASE("a shape for another tuning loads with its chord", "[session-state]")
{
    const auto session = oneSection(
        {.name = "Verse",
         .slots = {{.chord = shaped("Em", guitar::Shape{{0, 0, 2, 2, 0, 0, 0}}), .lengthBeats = kCommonTimeBarBeats}}});

    CHECK(roundTrip(session) == session);
}

TEST_CASE("an unreadable shape is dropped and the chord kept", "[session-state]")
{
    const auto tree = sessionTree(oneSection(
        {.slots = {{.chord = shaped("Em", guitar::Shape{{0, 2, 2, 0, 0, 0}}), .lengthBeats = kCommonTimeBarBeats}}}));
    chordAt(tree, 0).setProperty(ids::session::kShape, "02?000", nullptr);

    CHECK(restored(tree).sections.front().slots == std::vector{slot("Em", kCommonTimeBarBeats)});
}

TEST_CASE("a slot with a bad length is dropped", "[session-state]")
{
    for (const char* length : {"0", "-1", "inf", "nan", "abc", "", "257", "1e12"})
    {
        auto tree =
            sessionTree(oneSection({.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats)}}));
        slotAt(tree, 0).setProperty(ids::session::kLength, length, nullptr);

        CHECK(restored(tree).sections.front().slots == std::vector{slot("C", kCommonTimeBarBeats)});
    }
}

TEST_CASE("a dropped slot inside or before a repeat drops the repeat", "[session-state]")
{
    for (const std::size_t damaged : {0uz, 1uz, 2uz})
    {
        auto tree = sessionTree(oneSection(repeatedSection()));
        slotAt(tree, damaged).setProperty(ids::session::kLength, "0", nullptr);

        CHECK_FALSE(restored(tree).sections.front().repeat.has_value());
    }
}

TEST_CASE("a dropped slot after a repeat keeps the repeat", "[session-state]")
{
    const auto tree = sessionTree(oneSection(repeatedSection()));
    slotAt(tree, 3).setProperty(ids::session::kLength, "0", nullptr);

    const auto section = restored(tree).sections.front();
    CHECK(section.slots.size() == 3);
    CHECK(section.repeat == repeatedSection().repeat);
}

TEST_CASE("a repeat that does not fit its section is dropped", "[session-state]")
{
    const auto tree = sessionTree(oneSection(repeatedSection()));
    firstSection(tree).getChildWithName(ids::session::kRepeat).setProperty(ids::session::kBody, 4, nullptr);

    CHECK_FALSE(restored(tree).sections.front().repeat.has_value());
}

TEST_CASE("a bad or too late section meter is dropped", "[session-state]")
{
    const Section section{.meter = theory::Meter{.changes = {{.startBeats = 0.0, .numerator = 6, .denominator = 8}}}};
    for (const auto& [id, value] : {std::pair<juce::Identifier, juce::var>{ids::session::kNumerator, 0},
                                    std::pair<juce::Identifier, juce::var>{ids::session::kStart, "1e9"}})
    {
        auto tree = sessionTree(oneSection(section));
        firstSection(tree)
            .getChildWithName(ids::session::kMeter)
            .getChildWithName(ids::session::kTimeSignature)
            .setProperty(id, value, nullptr);

        CHECK_FALSE(restored(tree).sections.front().meter.has_value());
    }
}

TEST_CASE("an unknown role is cleared and moods lose empty and repeated words", "[session-state]")
{
    auto tree =
        sessionTree(oneSection({.name = "Verse", .role = SectionRole::Verse, .moods = {"dark", "", "calm", "dark"}}));
    firstSection(tree).setProperty(ids::session::kRole, "anthem", nullptr);

    const auto section = restored(tree).sections.front();
    CHECK(section.name == "Verse");
    CHECK_FALSE(section.role.has_value());
    CHECK(section.moods == std::vector<std::string>{"dark", "calm"});
}

TEST_CASE("loaded moods keep list words only and at most three", "[session-state]")
{
    const auto tree =
        sessionTree(oneSection({.name = "Verse", .moods = {"summery", "dark", "calm", "dark", "warm", "tense"}}));

    CHECK(restored(tree).sections.front().moods == std::vector<std::string>{"dark", "calm", "warm"});
}

TEST_CASE("an unknown scale loads as no scale", "[session-state]")
{
    const Session session{.scale = key(theory::Letter::E, theory::kNatural, "aeolian")};
    for (const auto& [id, value] : {std::pair{ids::session::kType, "nonsense"}, std::pair{ids::session::kTonic, "H"}})
    {
        auto tree = sessionTree(session);
        tree.getChildWithName(ids::session::kScale).setProperty(id, value, nullptr);

        CHECK_FALSE(restored(tree).scale.has_value());
    }
}

TEST_CASE("a session with no readable sections gets one empty section", "[session-state]")
{
    juce::ValueTree tree(ids::session::kSession);
    tree.appendChild(juce::ValueTree("Nonsense"), nullptr);

    CHECK(restored(tree) == Session{});
}

TEST_CASE("loading keeps the first 64 sections and every chord in them", "[session-state]")
{
    constexpr std::size_t kTooManySlots = kBarsInFullSection + 1;
    const Section tooLong{.name = "Verse", .slots = std::vector(kTooManySlots, slot("Em", kCommonTimeBarBeats))};
    const auto tree = sessionTree(Session{.sections = std::vector(kMaxSections + 1, tooLong)});

    const auto sections = restored(tree).sections;

    CHECK(sections.size() == kMaxSections);
    CHECK(sections.back().slots.size() == kTooManySlots);
}

TEST_CASE("a saved name longer than the limit loads truncated", "[session-state]")
{
    auto tree = sessionTree(oneSection({.name = "Verse"}));
    firstSection(tree).setProperty(ids::session::kName, juce::String(std::string(kMaxSectionNameLength + 5, 'a')),
                                   nullptr);

    CHECK(restored(tree).sections.front().name == std::string(kMaxSectionNameLength, 'a'));
}

TEST_CASE("a saved blank name loads as the next free section name", "[session-state]")
{
    auto tree = sessionTree({.sections = {{.name = "Section 1"}, {.name = "Verse"}}});
    childrenOfType(tree, ids::session::kSection)[1].setProperty(ids::session::kName, "  ", nullptr);

    CHECK(restored(tree).sections[1].name == "Section 2");
}

TEST_CASE("recorded notes round-trip with their timing and velocity", "[session-state]")
{
    const std::vector<analysis::NoteEvent> notes{
        {.startBeats = 0.0, .durationBeats = 1.5, .note = 60, .velocity = theory::kHighestMidiVelocity},
        {.startBeats = 0.25, .durationBeats = 0.75, .note = 64, .velocity = 40}};

    CHECK(roundTrip({.recordedNotes = notes}).recordedNotes == notes);
}

TEST_CASE("a saved note with a value out of range is dropped", "[session-state]")
{
    const auto [property, value] = GENERATE(table<juce::Identifier, juce::var>({{ids::session::kNoteNumber, -1},
                                                                                {ids::session::kNoteNumber, 128},
                                                                                {ids::session::kVelocity, 0},
                                                                                {ids::session::kVelocity, 128},
                                                                                {ids::session::kStart, "-1"},
                                                                                {ids::session::kLength, "0"},
                                                                                {ids::session::kLength, "-1"}}));
    const std::vector<analysis::NoteEvent> notes{{.startBeats = 0.0, .durationBeats = 1.0, .note = 60, .velocity = 90},
                                                 {.startBeats = 1.0, .durationBeats = 1.0, .note = 62, .velocity = 90}};
    auto tree = sessionTree({.recordedNotes = notes});
    tree.getChildWithName(ids::session::kRecording).getChild(0).setProperty(property, value, nullptr);

    CHECK(restored(tree).recordedNotes == std::vector{notes[1]});
}
