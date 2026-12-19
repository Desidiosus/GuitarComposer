// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/RepeatHint.h"

#include "SketchTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace guitarcomposer::sketch;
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
    double lengthBeats = kCommonTimeBar;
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

std::string hintFor(const std::vector<Written>& written, const std::vector<std::size_t>& selected,
                    const std::optional<Repeat>& repeat = {}, const bool playing = kStopped)
{
    auto section = sectionOf(written);
    section.repeat = repeat;
    std::vector<SlotText> texts;
    for (const auto& each : written)
    {
        texts.push_back({.label = std::string(each.label), .numeral = {}});
    }
    return repeatHint(section, kCommonTime, selected, texts, playing);
}

const std::vector<Written> kFourBars{{"Em"}, {"C"}, {"G"}, {"D"}};
const Repeat kFirstTwoBars{.startSlot = 0, .bodySlotCount = 2, .passCount = kFourPasses};

} // namespace

TEST_CASE("the repeat hint asks to stop playback while playing", "[repeat-hint]")
{
    CHECK(hintFor(kFourBars, {0}, {}, kPlaying) == "Stop playback to change the repeat.");
}

TEST_CASE("the repeat hint asks for chords in an empty section", "[repeat-hint]")
{
    CHECK(hintFor({}, {}) == "Add chords to repeat them.");
}

TEST_CASE("the repeat hint for whole bars explains selecting a run", "[repeat-hint]")
{
    CHECK(hintFor(kFourBars, {1, 2}) == "Repeats the selected chords. Shift+click a chord to select a run.");
}

TEST_CASE("the repeat hint with nothing selected repeats the whole section", "[repeat-hint]")
{
    CHECK(hintFor(kFourBars, {}) == "Repeats the whole section. Select chords to repeat only those.");
}

TEST_CASE("the repeat hint names bars ending inside the last bar", "[repeat-hint]")
{
    CHECK(hintFor({{"Em"}, {"C", kHalfBar}}, {0, 1}) == "Repeats bars 1–2. A repeat holds whole bars.");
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

TEST_CASE("the repeat hint names a run of bars", "[repeat-hint]")
{
    CHECK(hintFor({{"C", kHalfBar}, {"G", kHalfBar}, {"Am", kHalfBar}, {"F", kHalfBar}}, {1, 2}) ==
          "Repeats bars 1–2. A repeat holds whole bars, so C and F come too.");
}

TEST_CASE("the repeat hint skips rests that come along", "[repeat-hint]")
{
    CHECK(hintFor({{kRest, kHalfBar}, {"G", kHalfBar}}, {1}) == "Repeats bar 1. A repeat holds whole bars.");
}

TEST_CASE("the repeat hint removes when the selection is inside", "[repeat-hint]")
{
    CHECK(hintFor(kFourBars, {1}, kFirstTwoBars) == "Removes the repeat. The chords stay.");
}

TEST_CASE("the repeat hint moves when the selection reaches outside", "[repeat-hint]")
{
    CHECK(hintFor(kFourBars, {1, 2}, kFirstTwoBars) ==
          "Moves the repeat to the selected chords. It still plays 4 times.");
}

TEST_CASE("the repeat hint warns that a moved repeat loses its endings", "[repeat-hint]")
{
    const Repeat withEndings{
        .startSlot = 0, .bodySlotCount = 1, .passCount = kMinPassCount, .endings = {ending(1, {1}), ending(1, {2})}};
    CHECK(hintFor(kFourBars, {3}, withEndings) ==
          "Moves the repeat to the selected chords. It still plays 2 times. Its endings go.");
}
