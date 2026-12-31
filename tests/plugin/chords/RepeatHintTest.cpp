// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/RepeatHint.h"

#include "SessionTestData.h"
#include "engine/progression/SectionEdit.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace guitarcomposer::session;
using namespace guitarcomposer::progression;
using namespace testdata;

namespace
{

constexpr double kHalfBar = 2.0;
constexpr double kQuarterNote = 1.0;
constexpr std::int32_t kFourPasses = 4;
constexpr bool kPlaying = true;
constexpr bool kStopped = false;

struct Written
{
    std::string_view label;
    double lengthBeats = kCommonTimeBarBeats;
};

constexpr std::string_view kRest;

Section sectionOf(const std::vector<Written>& written)
{
    Section section;
    for (const auto& [label, lengthBeats] : written)
    {
        section.slots.push_back(label == kRest ? noChord(lengthBeats) : slot(label, lengthBeats));
    }
    return section;
}

std::vector<SlotText> labelsOf(const std::vector<Written>& written)
{
    std::vector<SlotText> texts;
    for (const auto& each : written)
    {
        texts.push_back({.label = std::string(each.label), .numeral = {}});
    }
    return texts;
}

std::string hintFor(const std::vector<Written>& written, const std::vector<std::size_t>& selected,
                    const std::optional<Repeat>& repeat = {}, const bool playing = kStopped)
{
    auto section = sectionOf(written);
    section.repeat = repeat;
    return repeatHint(section, kCommonTime, selected, labelsOf(written), playing);
}

const std::vector<Written> kFourBars{{"Em"}, {"C"}, {"G"}, {"D"}};
const Repeat kFirstTwoBars{.startSlot = 0, .bodySlotCount = 2, .passCount = kFourPasses};
const Repeat kMiddleBars{.startSlot = 1, .bodySlotCount = 2};
const Repeat kThirdBarFirstEnding{.startSlot = 0, .bodySlotCount = 2, .firstEndingSlotCount = 1};
constexpr std::string_view kAddAction = "Drop it to add it";

} // namespace

TEST_CASE("the repeat hint asks to stop playback while playing", "[repeat-hint]")
{
    CHECK(hintFor(kFourBars, {0}, {}, kPlaying) == "Stop playback to change the repeat.");
}

TEST_CASE("the repeat hint asks for chords in an empty section", "[repeat-hint]")
{
    CHECK(hintFor({}, {}) == "Add chords to repeat them.");
}

TEST_CASE("the repeat hint for whole bars explains shift click", "[repeat-hint]")
{
    CHECK(hintFor(kFourBars, {1, 2}) ==
          "Repeats the selected chords. Shift+click a chord to select the chords up to it.");
}

TEST_CASE("the repeat hint with nothing selected repeats the whole section", "[repeat-hint]")
{
    CHECK(hintFor(kFourBars, {}) == "Repeats the whole section. Select chords to repeat only those.");
}

TEST_CASE("the repeat hint for chords that end inside a bar explains shift click", "[repeat-hint]")
{
    CHECK(hintFor({{"Em"}, {"C", kHalfBar}}, {0, 1}) ==
          "Repeats the selected chords. Shift+click a chord to select the chords up to it.");
}

TEST_CASE("the repeat hint names the bar a part-bar selection repeats", "[repeat-hint]")
{
    CHECK(hintFor({{"Am"}, {"C", kHalfBar}, {"G", kHalfBar}}, {2}) ==
          "Repeats bar 2. A repeat holds whole bars, so C comes too.");
}

TEST_CASE("the repeat hint lists every chord that comes along", "[repeat-hint]")
{
    CHECK(hintFor({{"C", kQuarterNote}, {"D", kQuarterNote}, {"E", kQuarterNote}, {"F", kQuarterNote}}, {3}) ==
          "Repeats bar 1. A repeat holds whole bars, so C, D and E come too.");
}

TEST_CASE("the repeat hint names several bars", "[repeat-hint]")
{
    CHECK(hintFor({{"C", kHalfBar}, {"G", kHalfBar}, {"Am", kHalfBar}, {"F", kHalfBar}}, {1, 2}) ==
          "Repeats bars 1–2. A repeat holds whole bars, so C and F come too.");
}

TEST_CASE("the repeat hint skips rests that come along", "[repeat-hint]")
{
    CHECK(hintFor({{kRest, kHalfBar}, {"G", kHalfBar}}, {1}) == "Repeats bar 1. A repeat holds whole bars.");
}

TEST_CASE("the repeat hint promises no whole bars when the last bar is short", "[repeat-hint]")
{
    CHECK(hintFor({{"Em"}, {"C", kQuarterNote}, {"G", kQuarterNote}}, {1}) == "Repeats bar 2. G comes too.");
    CHECK(hintFor({{"Em"}, {"C", kQuarterNote}, {kRest, kQuarterNote}}, {1}) == "Repeats bar 2.");
}

TEST_CASE("the repeat hint removes when the selection is inside", "[repeat-hint]")
{
    CHECK(hintFor(kFourBars, {1}, kFirstTwoBars) == "Removes the repeat. The chords stay.");
}

TEST_CASE("the repeat hint removes when the selection has a chord outside", "[repeat-hint]")
{
    CHECK(hintFor(kFourBars, {1, 2}, kFirstTwoBars) == "Removes the repeat. The chords stay.");
}

TEST_CASE("the end sign hint says how many times the repeat plays", "[repeat-hint]")
{
    CHECK(repeatSignHint(kStopped, kFourPasses) ==
          "Plays 4 times. Click to change how many. Drag it to change which bars repeat.");
}

TEST_CASE("the start sign hint says what dragging it does", "[repeat-hint]")
{
    CHECK(repeatSignHint(kStopped, std::nullopt) == "Drag it to change which bars repeat.");
}

TEST_CASE("the bar error hint says which bar a sign is in", "[repeat-hint]")
{
    const auto section =
        withRepeat(sectionOf({{"Em"}, {"C", kHalfBar}, {"G"}, {"D"}}), {.startSlot = 2, .bodySlotCount = 2});

    CHECK(barErrorHint(section, kCommonTime, SignKind::RepeatStart) == "The repeat starts inside bar 2.");
    CHECK(barErrorHint(section, kCommonTime, SignKind::RepeatEnd) == "The repeat ends inside bar 4.");
}

TEST_CASE("the bar error hint names the bar the first ending ends in", "[repeat-hint]")
{
    const auto section =
        withRepeat(sectionOf({{"Em"}, {"C"}, {"G", kHalfBar}, {"D"}}), {.bodySlotCount = 1, .firstEndingSlotCount = 2});

    CHECK(barErrorHint(section, kCommonTime, SignKind::RepeatEnd) == "The repeat ends inside bar 3.");
}

TEST_CASE("a sign on a bar line has no bar error hint", "[repeat-hint]")
{
    const auto section = withRepeat(sectionOf(kFourBars), kMiddleBars);

    CHECK_FALSE(barErrorHint(section, kCommonTime, SignKind::RepeatStart).has_value());
    CHECK_FALSE(barErrorHint(section, kCommonTime, SignKind::RepeatEnd).has_value());
}

TEST_CASE("the sign hint asks to stop playback while playing", "[repeat-hint]")
{
    CHECK(repeatSignHint(kPlaying, kFourPasses) == "Stop playback to change the repeat.");
}

TEST_CASE("a drop before the start sign is added before the repeat", "[repeat-hint]")
{
    const auto repeated = withRepeat(sectionOf(kFourBars), kMiddleBars);

    CHECK(repeatDropHint(repeated, labelsOf(kFourBars),
                         {.kind = DropKind::Insert, .index = 1, .segmentSource = SegmentSource::PreviousSlot},
                         kAddAction, {}) == "Drop it to add it before the repeat.");
}

TEST_CASE("a drop after the start sign names the chord it goes before", "[repeat-hint]")
{
    const auto repeated = withRepeat(sectionOf(kFourBars), kMiddleBars);

    CHECK(repeatDropHint(repeated, labelsOf(kFourBars), {.kind = DropKind::Insert, .index = 1}, kAddAction, {}) ==
          "Drop it to add it inside the repeat, before C.");
}

TEST_CASE("a drop before the end sign names the chord it goes after", "[repeat-hint]")
{
    const auto repeated = withRepeat(sectionOf(kFourBars), kMiddleBars);

    CHECK(repeatDropHint(repeated, labelsOf(kFourBars),
                         {.kind = DropKind::Insert, .index = 3, .segmentSource = SegmentSource::PreviousSlot},
                         kAddAction, {}) == "Drop it to add it inside the repeat, after G.");
}

TEST_CASE("a drop after the end sign is added after the repeat", "[repeat-hint]")
{
    const auto repeated = withRepeat(sectionOf(kFourBars), kMiddleBars);

    CHECK(repeatDropHint(repeated, labelsOf(kFourBars), {.kind = DropKind::Insert, .index = 3}, kAddAction, {}) ==
          "Drop it to add it after the repeat.");
}

TEST_CASE("a drop left of the first ending's start is added before the ending", "[repeat-hint]")
{
    const auto repeated = withRepeat(sectionOf(kFourBars), kThirdBarFirstEnding);

    CHECK(repeatDropHint(repeated, labelsOf(kFourBars),
                         {.kind = DropKind::Insert, .index = 2, .segmentSource = SegmentSource::PreviousSlot},
                         kAddAction, {}) == "Drop it to add it before the first ending, after C.");
}

TEST_CASE("a drop right of the first ending's start is added inside the ending", "[repeat-hint]")
{
    const auto repeated = withRepeat(sectionOf(kFourBars), kThirdBarFirstEnding);

    CHECK(repeatDropHint(repeated, labelsOf(kFourBars), {.kind = DropKind::Insert, .index = 2}, kAddAction, {}) ==
          "Drop it to add it inside the first ending, before G.");
}

TEST_CASE("a drop before the end sign is added inside the first ending", "[repeat-hint]")
{
    const auto repeated = withRepeat(sectionOf(kFourBars), kThirdBarFirstEnding);

    CHECK(repeatDropHint(repeated, labelsOf(kFourBars),
                         {.kind = DropKind::Insert, .index = 3, .segmentSource = SegmentSource::PreviousSlot},
                         kAddAction, {}) == "Drop it to add it inside the first ending, after G.");
}

TEST_CASE("a moved chord is not named as its own neighbour", "[repeat-hint]")
{
    const auto repeated = withRepeat(sectionOf(kFourBars), kMiddleBars);

    CHECK(repeatDropHint(repeated, labelsOf(kFourBars),
                         {.kind = DropKind::Insert, .index = 3, .segmentSource = SegmentSource::PreviousSlot},
                         "Drop it to move it",
                         std::vector<std::size_t>{2}) == "Drop it to move it inside the repeat, after C.");
}

TEST_CASE("a moved chord that leaves a rest behind names the rest", "[repeat-hint]")
{
    const Repeat oneChordWithEndings{
        .startSlot = 1, .bodySlotCount = 1, .passCount = kMinPassCount, .firstEndingSlotCount = 1};
    const auto repeated = withRepeat(sectionOf(kFourBars), oneChordWithEndings);

    CHECK(repeatDropHint(repeated, labelsOf(kFourBars),
                         {.kind = DropKind::Insert, .index = 3, .segmentSource = SegmentSource::PreviousSlot},
                         "Drop it to move it",
                         std::vector<std::size_t>{2}) == "Drop it to move it inside the first ending, after the rest.");
}

namespace
{

std::optional<std::string> hintForEndSignHeldAt(const Section& section, const std::size_t index)
{
    return heldEndSignHint(section, applyEdit(section, MoveRepeatEnd{index}, kCommonTime).section, kCommonTime);
}

} // namespace

TEST_CASE("an end sign held further right says how long the first ending gets", "[repeat-hint]")
{
    const auto repeated = withRepeat(sectionOf(kFourBars), kThirdBarFirstEnding);

    CHECK(hintForEndSignHeldAt(repeated, 4) == "Let go here to make the first ending 2 bars long.");
}

TEST_CASE("an end sign held inside the first ending says how long the ending gets", "[repeat-hint]")
{
    const auto repeated =
        withRepeat(sectionOf(kFourBars), {.startSlot = 0, .bodySlotCount = 1, .firstEndingSlotCount = 3});

    CHECK(hintForEndSignHeldAt(repeated, 2) == "Let go here to make the first ending 1 bar long.");
}

TEST_CASE("an end sign held at the first ending's start says the endings go", "[repeat-hint]")
{
    const auto repeated = withRepeat(sectionOf(kFourBars), kThirdBarFirstEnding);

    CHECK(hintForEndSignHeldAt(repeated, 2) ==
          "Let go here to remove the endings. Their chords then play once after the repeat.");
}

TEST_CASE("an end sign held at its own place or without endings has no endings hint", "[repeat-hint]")
{
    CHECK_FALSE(hintForEndSignHeldAt(withRepeat(sectionOf(kFourBars), kThirdBarFirstEnding), 3).has_value());
    CHECK_FALSE(hintForEndSignHeldAt(withRepeat(sectionOf(kFourBars), kMiddleBars), 4).has_value());
}

TEST_CASE("the ending labels follow the pass count", "[repeat-hint]")
{
    CHECK(endingLabels(kMinPassCount) == EndingLabels{.first = "1.", .last = "2."});
    CHECK(endingLabels(kFourPasses) == EndingLabels{.first = "1.–3.", .last = "4."});
}

TEST_CASE("a drop away from the signs has no repeat hint", "[repeat-hint]")
{
    const auto repeated = withRepeat(sectionOf(kFourBars), kMiddleBars);

    CHECK_FALSE(repeatDropHint(repeated, labelsOf(kFourBars), {.kind = DropKind::Insert, .index = 2}, kAddAction, {})
                    .has_value());
}
