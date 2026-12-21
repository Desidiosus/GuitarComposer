// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/SketchState.h"

#include "SketchTestData.h"
#include "engine/guitar/Voicing.h"
#include "engine/guitar/shapes/Shape.h"
#include "engine/theory/pitch/Interval.h"
#include "plugin/state/StateValues.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace guitarcomposer::sketch;
using namespace testdata;

namespace
{

constexpr double kHalfBar = 2.0;
constexpr std::int32_t kThreePasses = 3;
constexpr std::uint64_t kSavedSectionId = 1234;

Sketch roundTrip(const Sketch& sketch)
{
    return restoreSketch(sketchTree(sketch), shippedCatalogue());
}

Sketch restored(const juce::ValueTree& tree)
{
    return restoreSketch(tree, shippedCatalogue());
}

SketchChord shaped(const std::string_view symbol, const guitar::Shape& shape)
{
    auto chord = sketchChord(symbol);
    chord.shape = shape;
    return chord;
}

Sketch oneSection(Section section)
{
    return {.sections = {std::move(section)}};
}

juce::ValueTree firstSection(const juce::ValueTree& tree)
{
    return tree.getChildWithName(ids::sketch::kSection);
}

juce::ValueTree slotAt(const juce::ValueTree& tree, const std::size_t index)
{
    const auto slots = childrenOfType(firstSection(tree), ids::sketch::kSlot);
    return index < slots.size() ? slots[index] : juce::ValueTree{};
}

SketchChord unnamed(const std::string_view symbol)
{
    auto chord = sketchChord(symbol);
    chord.name.reset();
    return chord;
}

juce::ValueTree chordAt(const juce::ValueTree& tree, const std::size_t index)
{
    return slotAt(tree, index).getChildWithName(ids::sketch::kChord);
}

juce::ValueTree chordNameAt(const juce::ValueTree& tree, const std::size_t index)
{
    return chordAt(tree, index).getChildWithName(ids::sketch::kChordName);
}

Section repeatedSection()
{
    return withRepeat(fourChords(),
                      Repeat{.startSlot = 1, .bodySlotCount = 1, .passCount = 2, .endings = {ending(1, {1})}});
}

} // namespace

TEST_CASE("a sketch with every field saves and loads back equal", "[sketch-state]")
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
        .repeat = Repeat{.startSlot = 0,
                         .bodySlotCount = 2,
                         .passCount = kThreePasses,
                         .endings = {ending(1, {1, 2}), ending(2, {3})}}};
    const Sketch sketch{.scale = key(theory::Letter::E, theory::kNatural, "aeolian"),
                        .sections = {verse, {.name = "Chorus", .slots = {slot("G", kCommonTimeBarBeats)}}}};

    CHECK(roundTrip(sketch) == sketch);
}

TEST_CASE("a new sketch saves and loads back as a new sketch", "[sketch-state]")
{
    CHECK(roundTrip(Sketch{}) == Sketch{});
}

TEST_CASE("section ids save and load back", "[sketch-state]")
{
    const auto sketch = withSectionIds({.sections = {{.name = "Verse"}, {.name = "Chorus"}}});

    const auto loaded = roundTrip(sketch);

    CHECK(loaded.sections[0].id == sketch.sections[0].id);
    CHECK(loaded.sections[1].id == sketch.sections[1].id);
}

TEST_CASE("an id with text after the number loads as a new id", "[sketch-state]")
{
    auto tree = sketchTree(oneSection({.name = "Verse"}));
    firstSection(tree).setProperty(ids::sketch::kId, sectionIdText(SectionId{kSavedSectionId}) + " old", nullptr);

    CHECK(restored(tree).sections.front().id != SectionId{kSavedSectionId});
}

TEST_CASE("a saved id of zero loads with a new id", "[sketch-state]")
{
    auto tree = sketchTree(oneSection({.name = "Verse"}));
    firstSection(tree).setProperty(ids::sketch::kId, sectionIdText(SectionId{}), nullptr);

    CHECK(restored(tree).sections.front().id != SectionId{});
}

TEST_CASE("a section repeating an earlier id loads with a new id", "[sketch-state]")
{
    const auto sketch = withSectionIds({.sections = {{.name = "Verse"}, {.name = "Chorus"}}});
    auto tree = sketchTree(sketch);
    childrenOfType(tree, ids::sketch::kSection)[1].setProperty(ids::sketch::kId, sectionIdText(sketch.sections[0].id),
                                                               nullptr);

    const auto loaded = restored(tree);

    CHECK(loaded.sections[0].id == sketch.sections[0].id);
    CHECK(loaded.sections[1].id != sketch.sections[0].id);
}

TEST_CASE("every catalogue chord on every root loads back equal", "[sketch-state]")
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
                const SketchChord saved{.midiNotes = guitar::blockVoicing(chord), .name = chord};
                const auto sketch =
                    oneSection({.name = "Verse", .slots = {{.chord = saved, .lengthBeats = kCommonTimeBarBeats}}});
                CHECK(roundTrip(sketch) == sketch);
            }
        }
    }
}

TEST_CASE("slot lengths load back exactly", "[sketch-state]")
{
    const auto sketch = oneSection({.name = "Verse", .slots = {noChord(0.1 + 0.2), noChord(1.0 / 3.0)}});

    CHECK(roundTrip(sketch) == sketch);
}

TEST_CASE("a missing sketch loads as a new sketch", "[sketch-state]")
{
    CHECK(restored(juce::ValueTree{}) == Sketch{});
}

TEST_CASE("a chord without readable notes loads as no chord", "[sketch-state]")
{
    for (const char* notes : {"", "abc", "128", "60 -1", "48 48 48 48 48 48 48 48 48", "64 60"})
    {
        auto tree = sketchTree(oneSection({.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kHalfBar)}}));
        chordAt(tree, 1).setProperty(ids::sketch::kNotes, notes, nullptr);

        CHECK(restored(tree).sections.front().slots == std::vector{slot("Em", kCommonTimeBarBeats), noChord(kHalfBar)});
    }
}

TEST_CASE("a name that disagrees with the notes is dropped", "[sketch-state]")
{
    const auto tree = sketchTree(oneSection({.slots = {slot("Em", kCommonTimeBarBeats)}}));
    chordNameAt(tree, 0).setProperty(ids::sketch::kRoot, "D", nullptr);

    CHECK(restored(tree).sections.front().slots.front().chord == unnamed("Em"));
}

TEST_CASE("a name that cannot be read is dropped and the chord kept", "[sketch-state]")
{
    for (const auto& [id, value] : {std::pair{ids::sketch::kIntervals, ""}, std::pair{ids::sketch::kRoot, "H"}})
    {
        auto tree = sketchTree(oneSection({.slots = {slot("Em", kCommonTimeBarBeats)}}));
        chordNameAt(tree, 0).setProperty(id, value, nullptr);

        CHECK(restored(tree).sections.front().slots.front().chord == unnamed("Em"));
    }
}

TEST_CASE("a shape for another tuning loads with its chord", "[sketch-state]")
{
    const auto sketch = oneSection(
        {.name = "Verse",
         .slots = {{.chord = shaped("Em", guitar::Shape{{0, 0, 2, 2, 0, 0, 0}}), .lengthBeats = kCommonTimeBarBeats}}});

    CHECK(roundTrip(sketch) == sketch);
}

TEST_CASE("an unreadable shape is dropped and the chord kept", "[sketch-state]")
{
    const auto tree = sketchTree(oneSection(
        {.slots = {{.chord = shaped("Em", guitar::Shape{{0, 2, 2, 0, 0, 0}}), .lengthBeats = kCommonTimeBarBeats}}}));
    chordAt(tree, 0).setProperty(ids::sketch::kShape, "02?000", nullptr);

    CHECK(restored(tree).sections.front().slots == std::vector{slot("Em", kCommonTimeBarBeats)});
}

TEST_CASE("a slot with a bad length is dropped", "[sketch-state]")
{
    for (const char* length : {"0", "-1", "inf", "nan", "abc", "", "257", "1e12"})
    {
        auto tree =
            sketchTree(oneSection({.slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats)}}));
        slotAt(tree, 0).setProperty(ids::sketch::kLength, length, nullptr);

        CHECK(restored(tree).sections.front().slots == std::vector{slot("C", kCommonTimeBarBeats)});
    }
}

TEST_CASE("a dropped slot inside or before a repeat drops the repeat", "[sketch-state]")
{
    for (const std::size_t damaged : {0uz, 1uz, 2uz})
    {
        auto tree = sketchTree(oneSection(repeatedSection()));
        slotAt(tree, damaged).setProperty(ids::sketch::kLength, "0", nullptr);

        CHECK_FALSE(restored(tree).sections.front().repeat.has_value());
    }
}

TEST_CASE("a dropped slot after a repeat keeps the repeat", "[sketch-state]")
{
    const auto tree = sketchTree(oneSection(repeatedSection()));
    slotAt(tree, 3).setProperty(ids::sketch::kLength, "0", nullptr);

    const auto section = restored(tree).sections.front();
    CHECK(section.slots.size() == 3);
    CHECK(section.repeat == repeatedSection().repeat);
}

TEST_CASE("a repeat that does not fit its section is dropped", "[sketch-state]")
{
    const auto tree = sketchTree(oneSection(repeatedSection()));
    firstSection(tree).getChildWithName(ids::sketch::kRepeat).setProperty(ids::sketch::kBody, 4, nullptr);

    CHECK_FALSE(restored(tree).sections.front().repeat.has_value());
}

TEST_CASE("a bad or too late section meter is dropped", "[sketch-state]")
{
    const Section section{.meter = theory::Meter{.changes = {{.startBeats = 0.0, .numerator = 6, .denominator = 8}}}};
    for (const auto& [id, value] : {std::pair<juce::Identifier, juce::var>{ids::sketch::kNumerator, 0},
                                    std::pair<juce::Identifier, juce::var>{ids::sketch::kStart, "1e9"}})
    {
        auto tree = sketchTree(oneSection(section));
        firstSection(tree)
            .getChildWithName(ids::sketch::kMeter)
            .getChildWithName(ids::sketch::kTimeSignature)
            .setProperty(id, value, nullptr);

        CHECK_FALSE(restored(tree).sections.front().meter.has_value());
    }
}

TEST_CASE("an unknown role is cleared and moods lose empty and repeated words", "[sketch-state]")
{
    auto tree =
        sketchTree(oneSection({.name = "Verse", .role = SectionRole::Verse, .moods = {"dark", "", "calm", "dark"}}));
    firstSection(tree).setProperty(ids::sketch::kRole, "anthem", nullptr);

    const auto section = restored(tree).sections.front();
    CHECK(section.name == "Verse");
    CHECK_FALSE(section.role.has_value());
    CHECK(section.moods == std::vector<std::string>{"dark", "calm"});
}

TEST_CASE("loaded moods keep list words only and at most three", "[sketch-state]")
{
    const auto tree =
        sketchTree(oneSection({.name = "Verse", .moods = {"summery", "dark", "calm", "dark", "warm", "tense"}}));

    CHECK(restored(tree).sections.front().moods == std::vector<std::string>{"dark", "calm", "warm"});
}

TEST_CASE("an unknown scale loads as no scale", "[sketch-state]")
{
    const Sketch sketch{.scale = key(theory::Letter::E, theory::kNatural, "aeolian")};
    for (const auto& [id, value] : {std::pair{ids::sketch::kType, "nonsense"}, std::pair{ids::sketch::kTonic, "H"}})
    {
        auto tree = sketchTree(sketch);
        tree.getChildWithName(ids::sketch::kScale).setProperty(id, value, nullptr);

        CHECK_FALSE(restored(tree).scale.has_value());
    }
}

TEST_CASE("a sketch with no readable sections gets one empty section", "[sketch-state]")
{
    juce::ValueTree tree(ids::sketch::kSketch);
    tree.appendChild(juce::ValueTree("Nonsense"), nullptr);

    CHECK(restored(tree) == Sketch{});
}

TEST_CASE("loading keeps the first 64 sections and the first 64 slots of each", "[sketch-state]")
{
    const Section full{.name = "Verse", .slots = std::vector(kMaxSlotsPerSection + 1, slot("Em", kCommonTimeBarBeats))};
    const auto tree = sketchTree(Sketch{.sections = std::vector(kMaxSections + 1, full)});

    const auto [scale, sections] = restored(tree);

    CHECK(sections.size() == kMaxSections);
    CHECK(sections.back().slots.size() == kMaxSlotsPerSection);
}

TEST_CASE("a saved name longer than the limit loads truncated", "[sketch-state]")
{
    auto tree = sketchTree(oneSection({.name = "Verse"}));
    firstSection(tree).setProperty(ids::sketch::kName, juce::String(std::string(kMaxSectionNameLength + 5, 'a')),
                                   nullptr);

    CHECK(restored(tree).sections.front().name == std::string(kMaxSectionNameLength, 'a'));
}

TEST_CASE("a saved blank name loads as the next free section name", "[sketch-state]")
{
    auto tree = sketchTree({.sections = {{.name = "Section 1"}, {.name = "Verse"}}});
    childrenOfType(tree, ids::sketch::kSection)[1].setProperty(ids::sketch::kName, "  ", nullptr);

    CHECK(restored(tree).sections[1].name == "Section 2");
}
