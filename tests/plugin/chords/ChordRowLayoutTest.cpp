// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordRowLayout.h"

#include "ChordRowLayoutHelpers.h"
#include "SessionTestData.h"
#include "plugin/chords/ChordPlacement.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace guitarcomposer::session;
using namespace guitarcomposer::progression;
using namespace testdata;
using Catch::Matchers::WithinAbs;

namespace
{

constexpr float kBarWidth = 144.0f;
constexpr double kQuarter = 1.0;
constexpr double kSixteenth = 0.25;
constexpr float kHitDistance = 6.0f;
constexpr RowHitDistances kRowHitDistances{.insertButton = kHitDistance, .edge = kHitDistance};
constexpr float kLabelWidth = 90.0f;
constexpr float kCountWidth = 30.0f;
constexpr float kWideEndSignAreaWidth = 32.0f;
constexpr float kGlyphWidth = 18.0f;
constexpr float kLineWidth = 2.0f;
constexpr float kGap = 5.0f;
constexpr float kInset = 2.0f;
constexpr float kTolerance = 0.001f;
constexpr float kViewWidth = 300.0f;
constexpr std::size_t kLongSection = 16;
constexpr bool kMoving = false;
constexpr bool kCopying = true;

ChordRowLayout signMoveLayout(const Section& section, const SignPosition target)
{
    const auto sectionAfterMove = applyEdit(section, signMoveEdit(target), kCommonTime).section;
    return layoutSignMove(section, sectionAfterMove, kCommonTime, kEighth,
                          {.beatWidth = kBeatWidth, .signWidth = kSignWidth}, kVisible, target);
}

ChordRowLayout layoutWithWideEndSignArea(const Section& section)
{
    return layoutChordRow(
        section, kCommonTime, kEighth,
        {.beatWidth = kBeatWidth, .signWidth = kSignWidth, .bracketedEndSignAreaMinWidth = kWideEndSignAreaWidth},
        kVisible);
}

Section restBetweenChords()
{
    return {.slots = {slot("C", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats)}};
}

Section sixteenthBetweenChords()
{
    return {.slots = {slot("C", kCommonTimeBarBeats), slot("G", kSixteenth), slot("D", kCommonTimeBarBeats)}};
}

void checkSpan(const std::optional<RowSpan>& span, const float left, const float width)
{
    REQUIRE(span.has_value());
    CHECK_THAT(span->left, WithinAbs(left, kTolerance));
    CHECK_THAT(span->width, WithinAbs(width, kTolerance));
}

RowDrop insertAt(const std::size_t index, const SegmentSource segmentSource = SegmentSource::NextSlot)
{
    return {.kind = DropKind::Insert, .index = index, .segmentSource = segmentSource};
}

std::vector<RowLine> barLines(const ChordRowLayout& layout)
{
    std::vector<RowLine> bars;
    for (const auto& line : linesBetween(layout, 0.0f, layout.width))
    {
        if (line.barNumber)
        {
            bars.push_back(line);
        }
    }
    return bars;
}

std::vector<float> gridLinesBefore(const ChordRowLayout& layout, const float x)
{
    std::vector<float> grid;
    for (const auto& line : linesBetween(layout, 0.0f, layout.width))
    {
        if (!line.barNumber && line.x < x)
        {
            grid.push_back(line.x);
        }
    }
    return grid;
}

} // namespace

TEST_CASE("one-bar chords sit a bar apart", "[chord-row-layout]")
{
    const auto layout = layoutOf(fourChords());
    REQUIRE(layout.blocks.size() == 4);
    checkSpan(layout.blocks[1], kBarWidth, kBarWidth);
    CHECK_THAT(layout.sectionEnd, WithinAbs(4 * kBarWidth, kTolerance));
}

TEST_CASE("the add block button is one bar after the last chord", "[chord-row-layout]")
{
    checkSpan(layoutOf(fourChords()).addBlockButton, 4 * kBarWidth, kBarWidth);
}

TEST_CASE("an empty section puts the add block button in bar 1", "[chord-row-layout]")
{
    checkSpan(layoutOf(Section{}).addBlockButton, 0.0f, kBarWidth);
}

TEST_CASE("a full section has no add block button", "[chord-row-layout]")
{
    CHECK_FALSE(layoutOf(fullSection()).addBlockButton.has_value());
}

TEST_CASE("a section with less than a bar left has no add block button", "[chord-row-layout]")
{
    auto section = fullSection();
    section.slots.pop_back();
    CHECK_FALSE(layoutOf(section).addBlockButton.has_value());
}

TEST_CASE("the row fills the view and ends one bar past the add block button", "[chord-row-layout]")
{
    CHECK_THAT(layoutOf(fourChords()).width, WithinAbs(kVisible, kTolerance));

    Section longSection;
    longSection.slots.assign(kLongSection, slot("C", kCommonTimeBarBeats));
    CHECK_THAT(layoutOf(longSection).width, WithinAbs((kLongSection + 2) * kBarWidth, kTolerance));
}

TEST_CASE("the row ends at bar 64 when the section is nearly or completely full", "[chord-row-layout]")
{
    for (const auto barCount : {kBarsInFullSection - 1, kBarsInFullSection})
    {
        CHECK_THAT(layoutOf(oneBarChords(barCount)).width, WithinAbs(kBarsInFullSection * kBarWidth, kTolerance));
    }
}

TEST_CASE("the row of a section past bar 64 ends with its last chord", "[chord-row-layout]")
{
    const auto layout = layoutOf(oneBarChords(kBarsInFullSection + 1));

    CHECK_THAT(layout.width, WithinAbs(layout.sectionEnd, kTolerance));
}

TEST_CASE("bar lines follow a three four section meter", "[chord-row-layout]")
{
    auto section = fourChords();
    section.meter = theory::Meter{{{.numerator = 3, .denominator = 4}}};

    const auto layout = layoutOf(section);
    const auto bars = barLines(layout);

    REQUIRE(bars.size() >= 3);
    for (std::size_t index = 0; index < 3; ++index)
    {
        CHECK_THAT(bars[index].x, WithinAbs(static_cast<float>(index) * 3 * kBeatWidth, kTolerance));
        CHECK(bars[index].barNumber == static_cast<std::int32_t>(index) + 1);
    }
}

TEST_CASE("grid lines split each bar at the grid step", "[chord-row-layout]")
{
    const auto grid = gridLinesBefore(layoutOf(fourChords()), kBarWidth);
    REQUIRE(grid.size() == 7);
    for (std::size_t index = 0; index < grid.size(); ++index)
    {
        CHECK_THAT(grid[index], WithinAbs(static_cast<float>(index + 1) * kBeatWidth / 2, kTolerance));
    }
}

TEST_CASE("lines from the middle of the row keep their bar numbers", "[chord-row-layout]")
{
    const auto layout = layoutOf(fourChords(), kQuarter);

    const auto lines = linesBetween(layout, 2.5f * kBarWidth, 3.5f * kBarWidth);

    REQUIRE(lines.size() == 5);
    CHECK_THAT(lines.front().x, WithinAbs(2.5f * kBarWidth, kTolerance));
    CHECK_FALSE(lines.front().barNumber);
    CHECK_THAT(lines[2].x, WithinAbs(3 * kBarWidth, kTolerance));
    CHECK(lines[2].barNumber == 4);
    CHECK_THAT(lines.back().x, WithinAbs(3.5f * kBarWidth, kTolerance));
}

TEST_CASE("lines from the middle of a three four row start at its bar", "[chord-row-layout]")
{
    auto section = fourChords();
    section.meter = theory::Meter{{{.numerator = 3, .denominator = 4}}};
    const auto layout = layoutOf(section, kQuarter);

    const auto lines = linesBetween(layout, 7 * kBeatWidth, 10 * kBeatWidth);

    REQUIRE(lines.size() == 4);
    CHECK_THAT(lines[2].x, WithinAbs(9 * kBeatWidth, kTolerance));
    CHECK(lines[2].barNumber == 4);
}

TEST_CASE("x and beats convert both ways", "[chord-row-layout]")
{
    CHECK_THAT(beatsAt(layoutOf(fourChords()), 180.0f), WithinAbs(5.0, kTolerance));
}

TEST_CASE("a gap is found only near a boundary between chords", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);
    CHECK(gapAt(layout, section, kBarWidth + 2, kHitDistance) == insertAt(1));
    CHECK_FALSE(gapAt(layout, section, kBarWidth / 2, kHitDistance).has_value());
    CHECK_FALSE(gapAt(layout, section, 0.0f, kHitDistance).has_value());
    CHECK_FALSE(gapAt(layout, section, 4 * kBarWidth, kHitDistance).has_value());
}

TEST_CASE("a copy lands at the nearest index counted with the original", "[chord-row-layout]")
{
    const auto layout = layoutOf(fourChords());
    CHECK(insertDropAt(layout, 430.0f).index == 3);
    CHECK(insertDropAt(layout, 150.0f).index == 1);
}

TEST_CASE("the selected chord's edges are hit from both sides of a boundary", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);
    CHECK(hitAt(layout, section, 2 * kBarWidth - 1, RowArea::Lane, {1}, kRowHitDistances) ==
          RowHit{.kind = RowHitKind::EndEdge, .index = 1});
    CHECK(hitAt(layout, section, 2 * kBarWidth + 1, RowArea::Lane, {1}, kRowHitDistances) ==
          RowHit{.kind = RowHitKind::EndEdge, .index = 1});
    CHECK(hitAt(layout, section, kBarWidth + 1, RowArea::Lane, {1}, kRowHitDistances) ==
          RowHit{.kind = RowHitKind::StartEdge, .index = 1});
    CHECK(hitAt(layout, section, kBarWidth - 1, RowArea::Lane, {1}, kRowHitDistances) ==
          RowHit{.kind = RowHitKind::StartEdge, .index = 1});
}

TEST_CASE("an unselected chord has no edges", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);
    CHECK(hitAt(layout, section, 2 * kBarWidth - 1, RowArea::Lane, {}, kRowHitDistances) ==
          RowHit{.kind = RowHitKind::Block, .index = 1});
}

TEST_CASE("every selected chord has an end edge", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);
    const auto hit = [&](const float x)
    { return hitAt(layout, section, x, RowArea::Lane, {0, 1, 3}, kRowHitDistances); };

    CHECK(hit(kBarWidth - 1) == RowHit{.kind = RowHitKind::EndEdge, .index = 0});
    CHECK(hit(kBarWidth + 1) == RowHit{.kind = RowHitKind::EndEdge, .index = 0});
    CHECK(hit(2 * kBarWidth + 1) == RowHit{.kind = RowHitKind::EndEdge, .index = 1});
    CHECK(hit(4 * kBarWidth - 1) == RowHit{.kind = RowHitKind::EndEdge, .index = 3});
}

TEST_CASE("a selected chord after an unselected one has a start edge", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);

    CHECK(hitAt(layout, section, 3 * kBarWidth + 1, RowArea::Lane, {0, 1, 3}, kRowHitDistances) ==
          RowHit{.kind = RowHitKind::StartEdge, .index = 3});
}

TEST_CASE("a selected chord after a narrow selected one has no start edge", "[chord-row-layout]")
{
    const auto section = sixteenthBetweenChords();
    const auto layout = layoutOf(section);
    const float pastEndEdge = layout.blocks[2].left + kHitDistance - kTolerance;

    CHECK(hitAt(layout, section, pastEndEdge, RowArea::Lane, {1, 2}, kRowHitDistances) ==
          RowHit{.kind = RowHitKind::Block, .index = 2});
}

TEST_CASE("gaps are hit only in the ruler", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);
    CHECK(hitAt(layout, section, 2 * kBarWidth + 1, RowArea::Ruler, {1}, kRowHitDistances) ==
          RowHit{.kind = RowHitKind::Gap, .index = 2});
    CHECK(hitAt(layout, section, kBarWidth / 2, RowArea::Ruler, {}, kRowHitDistances) == RowHit{});
}

TEST_CASE("the first chord has no start edge", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);
    CHECK(hitAt(layout, section, 1.0f, RowArea::Lane, {0}, kRowHitDistances) ==
          RowHit{.kind = RowHitKind::Block, .index = 0});
}

TEST_CASE("a short selected chord offers its nearer edge", "[chord-row-layout]")
{
    const Section section{
        .slots = {slot("C", kCommonTimeBarBeats), slot("G", kEighth), slot("D", kCommonTimeBarBeats)}};
    const auto layout = layoutOf(section);
    const float start = kBarWidth;
    const float width = kBeatWidth / 2;
    CHECK(hitAt(layout, section, start + 2, RowArea::Lane, {1}, kRowHitDistances) ==
          RowHit{.kind = RowHitKind::StartEdge, .index = 1});
    CHECK(hitAt(layout, section, start + width - 2, RowArea::Lane, {1}, kRowHitDistances) ==
          RowHit{.kind = RowHitKind::EndEdge, .index = 1});
}

TEST_CASE("a long chord's edge hit distance stops at the limit", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);
    const auto hit = [&](const float x) { return hitAt(layout, section, x, RowArea::Lane, {1}, kRowHitDistances); };

    CHECK(hit(kBarWidth + kHitDistance + 1) == RowHit{.kind = RowHitKind::Block, .index = 1});
    CHECK(hit(2 * kBarWidth - kHitDistance - 1) == RowHit{.kind = RowHitKind::Block, .index = 1});
}

TEST_CASE("a long chord's edge hit distance is a quarter of a narrow neighbour", "[chord-row-layout]")
{
    const auto section = sixteenthBetweenChords();
    const auto layout = layoutOf(section);
    const float start = kBarWidth;
    const float width = kBeatWidth / 4;
    const float end = start + width;
    const float quarter = width / 4;
    const auto hit = [&](const float x, const std::size_t selected)
    { return hitAt(layout, section, x, RowArea::Lane, {selected}, kRowHitDistances); };

    CHECK(hit(start - kHitDistance + kTolerance, 0) == RowHit{.kind = RowHitKind::EndEdge, .index = 0});
    CHECK(hit(start + quarter - kTolerance, 0) == RowHit{.kind = RowHitKind::EndEdge, .index = 0});
    CHECK(hit(start + quarter + kTolerance, 0) == RowHit{.kind = RowHitKind::Block, .index = 1});
    CHECK(hit(end - quarter - kTolerance, 2) == RowHit{.kind = RowHitKind::Block, .index = 1});
    CHECK(hit(end - quarter + kTolerance, 2) == RowHit{.kind = RowHitKind::StartEdge, .index = 2});
    CHECK(hit(end + kHitDistance - kTolerance, 2) == RowHit{.kind = RowHitKind::StartEdge, .index = 2});
}

TEST_CASE("a narrow chord's edge hit distance is a quarter of its width", "[chord-row-layout]")
{
    const auto section = sixteenthBetweenChords();
    const auto layout = layoutOf(section);
    const float start = kBarWidth;
    const float width = kBeatWidth / 4;
    const float quarter = width / 4;
    const auto hit = [&](const float x) { return hitAt(layout, section, x, RowArea::Lane, {1}, kRowHitDistances); };

    CHECK(hit(start - quarter + kTolerance) == RowHit{.kind = RowHitKind::StartEdge, .index = 1});
    CHECK(hit(start + quarter - kTolerance) == RowHit{.kind = RowHitKind::StartEdge, .index = 1});
    CHECK(hit(start + width / 2) == RowHit{.kind = RowHitKind::Block, .index = 1});
    CHECK(hit(start + width - quarter + kTolerance) == RowHit{.kind = RowHitKind::EndEdge, .index = 1});
    CHECK(hit(start + width + quarter - kTolerance) == RowHit{.kind = RowHitKind::EndEdge, .index = 1});
    CHECK(hit(start - quarter - kTolerance) == RowHit{.kind = RowHitKind::Block, .index = 0});
    CHECK(hit(start + width + quarter + kTolerance) == RowHit{.kind = RowHitKind::Block, .index = 2});
}

TEST_CASE("the nearest boundary within hit distance takes the gap", "[chord-row-layout]")
{
    Section section;
    section.slots.assign(4, slot("C", kSixteenth));
    const auto layout = layoutOf(section);
    const float width = kBeatWidth / 4;

    CHECK(gapAt(layout, section, 2 * width - 1, width) == insertAt(2));
    CHECK(gapAt(layout, section, 3 * width - 1, 2 * width) == insertAt(3));
    CHECK(gapAt(layout, section, 2 * width - 1, 2 * width) == insertAt(2));
}

TEST_CASE("blocks and the add block button are hit away from boundaries", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);
    CHECK(hitAt(layout, section, kBarWidth / 2, RowArea::Lane, {}, kRowHitDistances) ==
          RowHit{.kind = RowHitKind::Block, .index = 0});
    CHECK(hitAt(layout, section, 4.5f * kBarWidth, RowArea::Lane, {}, kRowHitDistances) ==
          RowHit{.kind = RowHitKind::AddBlockButton, .index = 4});
    CHECK(hitAt(layout, section, 7 * kBarWidth, RowArea::Lane, {}, kRowHitDistances) == RowHit{});
}

TEST_CASE("a gap is offered only where a bar of its time signature fits", "[chord-row-layout]")
{
    constexpr std::size_t kFourFourBars = kBarsInFullSection - 2;
    constexpr double kThreeFourBarBeats = 3.0;
    constexpr double kFourFourBeats = kFourFourBars * kCommonTimeBarBeats;
    Section section{.meter = theory::Meter{.changes = {{}, {.startBeats = kFourFourBeats, .numerator = 3}}}};
    section.slots.assign(kFourFourBars, slot("C", kCommonTimeBarBeats));
    section.slots.push_back(slot("G", kThreeFourBarBeats));
    const auto layout = layoutOf(section);

    CHECK(layout.addBlockButton.has_value());
    CHECK_FALSE(gapAt(layout, section, layout.blocks[1].left, kHitDistance).has_value());
    CHECK(gapAt(layout, section, layout.blocks.back().left, kHitDistance) == insertAt(kFourFourBars));
}

TEST_CASE("a full section offers no gap", "[chord-row-layout]")
{
    const auto section = fullSection();
    const auto layout = layoutOf(section);
    CHECK_FALSE(gapAt(layout, section, kBeatWidth, kHitDistance).has_value());
    CHECK(hitAt(layout, section, kBeatWidth, RowArea::Ruler, {}, kRowHitDistances) == RowHit{});
}

TEST_CASE("the length label ends where a lengthened chord ends", "[chord-row-layout]")
{
    const RowSpan block{.left = kBarWidth, .width = kBarWidth + 2 * kBeatWidth};

    CHECK_THAT(lengthLabelLeft(block, RowEdge::End, kLabelWidth, kVisible),
               WithinAbs(block.right() - kLabelWidth, kTolerance));
}

TEST_CASE("the length label starts where a chord with a moved start starts", "[chord-row-layout]")
{
    const RowSpan block{.left = kBarWidth + 2 * kBeatWidth, .width = 2 * kBeatWidth};

    CHECK_THAT(lengthLabelLeft(block, RowEdge::Start, kLabelWidth, kVisible), WithinAbs(block.left, kTolerance));
}

TEST_CASE("the length label of a short first chord stays inside the row", "[chord-row-layout]")
{
    const RowSpan sixteenth{.left = 0.0f, .width = kBeatWidth / 4};

    CHECK_THAT(lengthLabelLeft(sixteenth, RowEdge::End, kLabelWidth, kVisible), WithinAbs(0.0f, kTolerance));
}

TEST_CASE("the length label of a chord at the row's end stays inside the row", "[chord-row-layout]")
{
    const RowSpan last{.left = kVisible - kBeatWidth, .width = kBeatWidth};

    CHECK_THAT(lengthLabelLeft(last, RowEdge::Start, kLabelWidth, kVisible),
               WithinAbs(kVisible - kLabelWidth, kTolerance));
}

TEST_CASE("a click past the last chord hits no block", "[chord-row-layout]")
{
    const auto layout = layoutOf(fourChords());
    CHECK_FALSE(blockAt(layout, 600.0f).has_value());
    CHECK(blockAt(layout, 10.0f) == 0);
}

TEST_CASE("a drop on a rest fills it", "[chord-row-layout]")
{
    const auto section = restBetweenChords();
    const auto layout = layoutOf(section);

    CHECK(replaceOrInsertDropAt(layout, section, kBarWidth * 1.2f) == RowDrop{.kind = DropKind::Replace, .index = 1});
    CHECK(replaceOrInsertDropAt(layout, section, kBarWidth * 1.8f) == RowDrop{.kind = DropKind::Replace, .index = 1});
}

TEST_CASE("a drop in a chord's insert zone inserts there", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);

    CHECK(replaceOrInsertDropAt(layout, section, kBarWidth * 1.2f) == RowDrop{.kind = DropKind::Insert, .index = 1});
    CHECK(replaceOrInsertDropAt(layout, section, kBarWidth * 1.8f) == RowDrop{.kind = DropKind::Insert, .index = 2});
}

TEST_CASE("a drop on the middle of a chord replaces it", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);

    for (const float bars : {1.3f, 1.5f, 1.7f})
    {
        CHECK(replaceOrInsertDropAt(layout, section, kBarWidth * bars) ==
              RowDrop{.kind = DropKind::Replace, .index = 1});
    }
}

TEST_CASE("a long chord's insert zone is one beat wide", "[chord-row-layout]")
{
    const Section section{.slots = {slot("C", 4 * kCommonTimeBarBeats)}};
    const auto layout = layoutOf(section);

    CHECK(replaceOrInsertDropAt(layout, section, kBeatWidth * 0.9f) == RowDrop{.kind = DropKind::Insert, .index = 0});
    CHECK(replaceOrInsertDropAt(layout, section, kBeatWidth * 1.1f) == RowDrop{.kind = DropKind::Replace, .index = 0});
    CHECK(replaceOrInsertDropAt(layout, section, kBeatWidth * 14.9f) == RowDrop{.kind = DropKind::Replace, .index = 0});
    CHECK(replaceOrInsertDropAt(layout, section, kBeatWidth * 15.1f) == RowDrop{.kind = DropKind::Insert, .index = 1});
}

TEST_CASE("a two-beat chord's insert zone is a quarter of its width", "[chord-row-layout]")
{
    const Section section{.slots = {slot("C", kCommonTimeBarBeats / 2)}};
    const auto layout = layoutOf(section);
    const float width = layout.blocks.front().width;

    CHECK(replaceOrInsertDropAt(layout, section, width * 0.2f) == RowDrop{.kind = DropKind::Insert, .index = 0});
    CHECK(replaceOrInsertDropAt(layout, section, width * 0.3f) == RowDrop{.kind = DropKind::Replace, .index = 0});
}

TEST_CASE("a short chord can still be replaced", "[chord-row-layout]")
{
    const Section section{
        .slots = {slot("C", kCommonTimeBarBeats), slot("G", kEighth), slot("D", kCommonTimeBarBeats)}};
    const auto layout = layoutOf(section);
    const auto& shortBlock = layout.blocks[1];
    const float middle = shortBlock.left + shortBlock.width / 2;

    CHECK(replaceOrInsertDropAt(layout, section, middle) == RowDrop{.kind = DropKind::Replace, .index = 1});
    CHECK(replaceOrInsertDropAt(layout, section, shortBlock.left + 2) == RowDrop{.kind = DropKind::Insert, .index = 1});
    CHECK(replaceOrInsertDropAt(layout, section, shortBlock.right() - 2) ==
          RowDrop{.kind = DropKind::Insert, .index = 2});
}

TEST_CASE("a full section's chords can be replaced", "[chord-row-layout]")
{
    const auto section = fullSection();

    CHECK(replaceOrInsertDropAt(layoutOf(section), section, kBeatWidth * 1.5f) ==
          RowDrop{.kind = DropKind::Replace, .index = 1});
}

TEST_CASE("a drop past the end inserts at the end", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);

    CHECK(replaceOrInsertDropAt(layout, section, layout.sectionEnd + kBarWidth * 2.0f) ==
          RowDrop{.kind = DropKind::Insert, .index = section.slots.size()});
}

TEST_CASE("a file drop inserts at the nearest index even over a rest", "[chord-row-layout]")
{
    const auto section = restBetweenChords();
    const auto layout = layoutOf(section);

    CHECK(insertDropAt(layout, kBarWidth * 1.2f).index == 1);
    CHECK(insertDropAt(layout, kBarWidth * 1.8f).index == 2);
}

TEST_CASE("a copy dragged to the middle of a chord replaces it", "[chord-row-layout]")
{
    const auto section = fourChords();

    CHECK(draggedSlotDropAt(layoutOf(section), section, 0, kBarWidth * 2.5f, kCopying) ==
          RowDrop{.kind = DropKind::Replace, .index = 2});
}

TEST_CASE("a chord moved over the middle of another lands at its nearer edge", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);

    CHECK(draggedSlotDropAt(layout, section, 0, kBarWidth * 2.4f, kMoving) ==
          RowDrop{.kind = DropKind::Insert, .index = 2});
    CHECK(draggedSlotDropAt(layout, section, 0, kBarWidth * 2.6f, kMoving) ==
          RowDrop{.kind = DropKind::Insert, .index = 3});
    CHECK(draggedSlotDropAt(layout, section, 3, kBarWidth * 1.4f, kMoving) ==
          RowDrop{.kind = DropKind::Insert, .index = 1});
}

TEST_CASE("a chord moved onto a rest replaces it", "[chord-row-layout]")
{
    const auto section = restBetweenChords();

    CHECK(draggedSlotDropAt(layoutOf(section), section, 0, kBarWidth * 1.5f, kMoving) ==
          RowDrop{.kind = DropKind::Replace, .index = 1});
}

TEST_CASE("the drop index of a chord dragged to a later index counts its old slot", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);

    CHECK(draggedSlotDropAt(layout, section, 0, kBarWidth * 3, kMoving) ==
          RowDrop{.kind = DropKind::Insert, .index = 3});
    CHECK(draggedSlotDropAt(layout, section, 0, kBarWidth * 3, kCopying) ==
          RowDrop{.kind = DropKind::Insert, .index = 3});
}

TEST_CASE("a chord dropped on its own place has no drop", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);

    for (const float bars : {1.1f, 1.5f, 1.9f})
    {
        CHECK_FALSE(draggedSlotDropAt(layout, section, 1, kBarWidth * bars, kMoving).has_value());
    }
}

TEST_CASE("a chord moved past an identical one has a drop", "[chord-row-layout]")
{
    const auto section = oneBarChords({"Em", "Em", "C"});

    CHECK(draggedSlotDropAt(layoutOf(section), section, 0, kBarWidth * 2, kMoving) ==
          RowDrop{.kind = DropKind::Insert, .index = 2});
}

TEST_CASE("a copy on its own middle has no drop", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);

    CHECK_FALSE(draggedSlotDropAt(layout, section, 1, kBarWidth * 1.5f, kCopying).has_value());
    CHECK(draggedSlotDropAt(layout, section, 1, kBarWidth * 1.1f, kCopying) ==
          RowDrop{.kind = DropKind::Insert, .index = 1});
}

TEST_CASE("a rest dragged over itself has no drop", "[chord-row-layout]")
{
    const auto section = restBetweenChords();
    const auto layout = layoutOf(section);

    for (const float bars : {1.1f, 1.5f})
    {
        CHECK_FALSE(draggedSlotDropAt(layout, section, 1, kBarWidth * bars, kMoving).has_value());
        CHECK_FALSE(draggedSlotDropAt(layout, section, 1, kBarWidth * bars, kCopying).has_value());
    }
}

TEST_CASE("a rest dragged to the middle of a chord replaces it", "[chord-row-layout]")
{
    const auto section = restBetweenChords();

    CHECK(draggedSlotDropAt(layoutOf(section), section, 1, kBarWidth * 0.5f, kMoving) ==
          RowDrop{.kind = DropKind::Replace, .index = 0});
}

TEST_CASE("the drop index of a rest dragged to a later index counts its old slot", "[chord-row-layout]")
{
    const auto section = restBetweenChords();

    CHECK(draggedSlotDropAt(layoutOf(section), section, 1, kBarWidth * 3, kMoving) ==
          RowDrop{.kind = DropKind::Insert, .index = 3});
}

TEST_CASE("an ending's only chord moved to a later edge leaves its slot behind", "[chord-row-layout]")
{
    const auto section =
        withRepeat(fourChords(), {.startSlot = 0, .bodySlotCount = 1, .passCount = 2, .firstEndingSlotCount = 1});

    CHECK(draggedSlotDropAt(layoutOf(section), section, 1, kBarWidth * 4, kMoving) ==
          RowDrop{.kind = DropKind::Insert, .index = 4});
}

TEST_CASE("a rejected move of an ending's only chord has a drop", "[chord-row-layout]")
{
    const auto section = withRepeat(oneBarChords(kBarsInFullSection), {.bodySlotCount = 2, .firstEndingSlotCount = 1});
    const auto layout = layoutOf(section);

    CHECK(draggedSlotDropAt(layout, section, 2, layout.blocks[5].left, kMoving) == insertAt(5));
}

TEST_CASE("a chord just before a repeat dropped at its own start has no drop", "[chord-row-layout]")
{
    const auto atBarTwo = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto atBarThree = withRepeat(fourChords(), {.startSlot = 2, .bodySlotCount = 2});
    const auto layout = layoutOf(atBarTwo);

    CHECK_FALSE(draggedSlotDropAt(layout, atBarTwo, 0, layout.blocks[0].left + kNearEdge, kMoving).has_value());
    CHECK_FALSE(draggedSlotDropAt(layout, atBarTwo, 0, -kNearEdge, kMoving).has_value());
    CHECK_FALSE(draggedSlotDropAt(layoutOf(atBarThree), atBarThree, 1, kBarWidth + kNearEdge, kMoving).has_value());
}

TEST_CASE("dragged chords sit side by side around the pressed one", "[chord-row-layout]")
{
    const Section section{
        .slots = {slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats * 2), slot("Am", kCommonTimeBarBeats)}};
    const auto layout = layoutOf(section);
    const std::vector<std::size_t> dragged{0, 2};

    const auto spans = draggedSpans(layout, dragged, 2);

    REQUIRE(spans.size() == dragged.size());
    CHECK_THAT(spans[1].left, WithinAbs(layout.blocks[2].left, kTolerance));
    CHECK_THAT(spans[1].width, WithinAbs(layout.blocks[2].width, kTolerance));
    CHECK_THAT(spans[0].right(), WithinAbs(layout.blocks[2].left, kTolerance));
    CHECK_THAT(spans[0].width, WithinAbs(layout.blocks[0].width, kTolerance));
}

TEST_CASE("dragged chords on both sides of the pressed one keep their widths", "[chord-row-layout]")
{
    const Section section{
        .slots = {slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats * 2), slot("Am", kCommonTimeBarBeats)}};
    const auto layout = layoutOf(section);
    const std::vector<std::size_t> dragged{0, 1, 2};

    const auto spans = draggedSpans(layout, dragged, 1);

    REQUIRE(spans.size() == dragged.size());
    CHECK_THAT(spans[1].left, WithinAbs(layout.blocks[1].left, kTolerance));
    CHECK_THAT(spans[0].right(), WithinAbs(spans[1].left, kTolerance));
    CHECK_THAT(spans[2].left, WithinAbs(spans[1].right(), kTolerance));
    for (std::size_t position = 0; position < dragged.size(); ++position)
    {
        CHECK_THAT(spans[position].width, WithinAbs(layout.blocks[dragged[position]].width, kTolerance));
    }
}

namespace
{

Section middleBarsRepeated()
{
    return withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
}

float glyphLeft(const RowSign& sign)
{
    return sign.area.right() - kSignWidth + (kSignWidth - kGlyphWidth) / 2;
}

float glyphRight(const RowSign& sign)
{
    return glyphLeft(sign) + kGlyphWidth;
}

InsertLine lineAt(const ChordRowLayout& layout, const RowDrop drop)
{
    return insertLineAt(layout, drop,
                        {.lineWidth = kLineWidth, .gap = kGap, .blockInset = kInset, .signGlyphWidth = kGlyphWidth});
}

struct Gaps
{
    float left = 0.0f;
    float right = 0.0f;
};

Gaps gapsAround(const InsertLine& line, const float leftEdge, const float rightEdge)
{
    return {.left = line.centre - kLineWidth / 2 - (leftEdge - line.leftShift),
            .right = rightEdge + line.rightShift - (line.centre + kLineWidth / 2)};
}

} // namespace

TEST_CASE("each repeat sign takes its own space between bars", "[chord-row-layout]")
{
    const auto layout = layoutOf(middleBarsRepeated());

    REQUIRE(layout.repeatSigns);
    CHECK_THAT(layout.repeatSigns->start.area.left, WithinAbs(kBarWidth, kTolerance));
    CHECK_THAT(layout.repeatSigns->end.area.left, WithinAbs(3 * kBarWidth + kSignWidth, kTolerance));
}

TEST_CASE("the end sign stands after the first ending", "[chord-row-layout]")
{
    const auto layout = layoutOf(withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1}));

    REQUIRE(layout.repeatSigns);
    CHECK(positionOf(layout.repeatSigns->end) == SignPosition{.kind = SignKind::RepeatEnd, .index = 3});
}

TEST_CASE("the first bracket covers the first ending up to the end sign", "[chord-row-layout]")
{
    const auto layout = layoutOf(withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1}));

    REQUIRE(layout.endingBrackets);
    checkSpan(layout.endingBrackets->first, kSignWidth + 2 * kBarWidth, kBarWidth);
}

TEST_CASE("the last bracket is as long as the first", "[chord-row-layout]")
{
    const auto layout =
        layoutOf(withRepeat(oneBarChords(kLongSection), {.bodySlotCount = 2, .firstEndingSlotCount = 2}));

    REQUIRE(layout.endingBrackets);
    checkSpan(layout.endingBrackets->last, 2 * kSignWidth + 4 * kBarWidth, 2 * kBarWidth);
}

TEST_CASE("the last bracket is as long as a first ending that ends inside a bar", "[chord-row-layout]")
{
    constexpr float kFirstEndingWidth = kBarWidth + 3 * kBeatWidth;
    auto section = withRepeat(oneBarChords(kLongSection), {.bodySlotCount = 1, .firstEndingSlotCount = 2});
    section.slots[2].lengthBeats = 3 * kQuarter;

    const auto layout = layoutOf(section);

    REQUIRE(layout.endingBrackets);
    checkSpan(layout.endingBrackets->first, kSignWidth + kBarWidth, kFirstEndingWidth);
    checkSpan(layout.endingBrackets->last, 2 * kSignWidth + kBarWidth + kFirstEndingWidth, kFirstEndingWidth);
}

TEST_CASE("the last bracket is as long as a first ending that starts inside a bar", "[chord-row-layout]")
{
    auto section = withRepeat(oneBarChords(kLongSection), {.bodySlotCount = 1, .firstEndingSlotCount = 1});
    section.slots[0].lengthBeats = 3 * kQuarter;

    const auto layout = layoutOf(section);

    REQUIRE(layout.endingBrackets);
    checkSpan(layout.endingBrackets->first, kSignWidth + 3 * kBeatWidth, kBarWidth);
    checkSpan(layout.endingBrackets->last, 2 * kSignWidth + 3 * kBeatWidth + kBarWidth, kBarWidth);
}

TEST_CASE("the last bracket ends with the section when fewer bars follow", "[chord-row-layout]")
{
    const auto layout = layoutOf(withRepeat(fourChords(), {.bodySlotCount = 1, .firstEndingSlotCount = 2}));

    REQUIRE(layout.endingBrackets);
    checkSpan(layout.endingBrackets->last, 2 * kSignWidth + 3 * kBarWidth, kBarWidth);
}

TEST_CASE("endings at the section's end have no last bracket", "[chord-row-layout]")
{
    const auto layout = layoutOf(withRepeat(fourChords(), {.bodySlotCount = 3, .firstEndingSlotCount = 1}));

    REQUIRE(layout.endingBrackets);
    CHECK_FALSE(layout.endingBrackets->last.has_value());
}

TEST_CASE("each bracket starts at the line of its first bar", "[chord-row-layout]")
{
    const auto layout = layoutOf(withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1}));
    const auto bars = barLines(layout);

    CHECK_FALSE(endingBracketStartsAt(layout, bars[1].x));
    CHECK(endingBracketStartsAt(layout, bars[2].x));
    CHECK(endingBracketStartsAt(layout, bars[3].x));
}

TEST_CASE("a repeat without endings has no brackets", "[chord-row-layout]")
{
    CHECK_FALSE(layoutOf(middleBarsRepeated()).endingBrackets.has_value());
}

namespace
{

constexpr double kHalfBar = kCommonTimeBarBeats / 2;

Section sectionWithEndSignInsideBarTwo()
{
    return withRepeat({.slots = {slot("C", kCommonTimeBarBeats), slot("G", kHalfBar), slot("Am", kCommonTimeBarBeats)}},
                      {.startSlot = 0, .bodySlotCount = 2});
}

std::vector<std::int32_t> barNumbersWithErrors(const ChordRowLayout& layout)
{
    std::vector<std::int32_t> numbers;
    for (const auto& error : layout.barErrors)
    {
        numbers.push_back(error.barNumber);
    }
    return numbers;
}

} // namespace

TEST_CASE("a bar with a repeat sign inside it is split", "[chord-row-layout]")
{
    const auto layout = layoutOf(sectionWithEndSignInsideBarTwo());

    REQUIRE(layout.barErrors.size() == 1);
    CHECK(layout.barErrors[0].barNumber == 2);
    checkSpan(layout.barErrors[0].barSpan, kSignWidth + kBarWidth, kBarWidth + kSignWidth);
}

TEST_CASE("a repeat on bar lines splits no bar", "[chord-row-layout]")
{
    CHECK(layoutOf(middleBarsRepeated()).barErrors.empty());
}

TEST_CASE("a section without a repeat has no bar errors", "[chord-row-layout]")
{
    const Section section{.slots = {slot("C", kHalfBar), slot("G", kCommonTimeBarBeats)}};

    CHECK(layoutOf(section).barErrors.empty());
}

TEST_CASE("a repeat of 4/4 bars splits a bar in 3/4", "[chord-row-layout]")
{
    const auto layout = layoutChordRow(middleBarsRepeated(), kThreeFour, kEighth,
                                       {.beatWidth = kBeatWidth, .signWidth = kSignWidth}, kVisible);

    CHECK(barNumbersWithErrors(layout) == std::vector{2});
}

TEST_CASE("a first ending that starts inside a bar splits it", "[chord-row-layout]")
{
    const Section section{.slots = {slot("C", kCommonTimeBarBeats), slot("G", kHalfBar), slot("D", kHalfBar)}};

    const auto layout = layoutOf(withRepeat(section, {.bodySlotCount = 2, .firstEndingSlotCount = 1}));

    CHECK(barNumbersWithErrors(layout) == std::vector{2});
}

TEST_CASE("a repeat with endings that starts inside a bar splits it", "[chord-row-layout]")
{
    const Section section{.slots = {slot("C", kHalfBar), slot("G", kHalfBar), slot("D", kCommonTimeBarBeats)}};

    const auto layout = layoutOf(withRepeat(section, {.startSlot = 1, .bodySlotCount = 1, .firstEndingSlotCount = 1}));

    CHECK(barNumbersWithErrors(layout) == std::vector{1});
}

TEST_CASE("a first ending that ends inside a bar splits it", "[chord-row-layout]")
{
    const Section section{
        .slots = {slot("C", kCommonTimeBarBeats), slot("G", kHalfBar), slot("D", kCommonTimeBarBeats)}};

    const auto layout = layoutOf(withRepeat(section, {.bodySlotCount = 1, .firstEndingSlotCount = 1}));

    CHECK(barNumbersWithErrors(layout) == std::vector{2});
}

TEST_CASE("repeat signs inside different bars split both bars", "[chord-row-layout]")
{
    const Section section{.slots = {slot("C", kHalfBar), slot("G", kCommonTimeBarBeats), slot("D", kHalfBar)}};

    const auto layout = layoutOf(withRepeat(section, {.startSlot = 1, .bodySlotCount = 1}));

    CHECK(barNumbersWithErrors(layout) == std::vector{1, 2});
}

TEST_CASE("a bar with both repeat signs inside it is split once", "[chord-row-layout]")
{
    const Section section{.slots = {slot("C", kQuarter), slot("G", kQuarter), slot("D", kHalfBar)}};

    const auto layout = layoutOf(withRepeat(section, {.startSlot = 1, .bodySlotCount = 1}));

    CHECK(barNumbersWithErrors(layout) == std::vector{1});
}

TEST_CASE("a bar error's icon is centred without a repeat count or endings", "[chord-row-layout]")
{
    const auto error = layoutOf(sectionWithEndSignInsideBarTwo()).barErrors.at(0);

    CHECK_THAT(error.iconCentre, WithinAbs(error.barSpan.centre(), kTolerance));
}

TEST_CASE("a bar error's icon is above the wider side beside a repeat count", "[chord-row-layout]")
{
    auto section = sectionWithEndSignInsideBarTwo();
    section.repeat->passCount = kMinPassCount + 1;

    SECTION("the chord after the sign has more of the bar")
    {
        section.slots[1].lengthBeats = kQuarter;
        const auto error = layoutOf(section).barErrors.at(0);
        CHECK_THAT(error.iconCentre, WithinAbs(error.barSpan.right() - 3 * kBeatWidth / 2, kTolerance));
    }
    SECTION("equally wide sides")
    {
        const auto error = layoutOf(section).barErrors.at(0);
        CHECK_THAT(error.iconCentre, WithinAbs(error.barSpan.right() - kBarWidth / 4, kTolerance));
    }
}

TEST_CASE("a repeat count leaves the icon centred above the start sign's bar", "[chord-row-layout]")
{
    const Section section{.slots = {slot("C", kHalfBar), slot("G", kHalfBar + kCommonTimeBarBeats)}};

    const auto error =
        layoutOf(withRepeat(section, {.startSlot = 1, .bodySlotCount = 1, .passCount = kMinPassCount + 1}))
            .barErrors.at(0);

    CHECK_THAT(error.iconCentre, WithinAbs(error.barSpan.centre(), kTolerance));
}

TEST_CASE("a bar error's icon is above the wider side beside a last ending's label", "[chord-row-layout]")
{
    const Section section{
        .slots = {slot("C", kCommonTimeBarBeats), slot("G", kQuarter), slot("D", kCommonTimeBarBeats)}};

    const auto error = layoutOf(withRepeat(section, {.bodySlotCount = 1, .firstEndingSlotCount = 1})).barErrors.at(0);

    CHECK_THAT(error.iconCentre, WithinAbs(error.barSpan.right() - 3 * kBeatWidth / 2, kTolerance));
}

TEST_CASE("a bar error's icon is centred without a repeat count or last ending label", "[chord-row-layout]")
{
    const Section section{
        .slots = {slot("C", kCommonTimeBarBeats), slot("G", kCommonTimeBarBeats), slot("D", kHalfBar)}};

    const auto error = layoutOf(withRepeat(section, {.bodySlotCount = 2, .firstEndingSlotCount = 1})).barErrors.at(0);

    CHECK_THAT(error.iconCentre, WithinAbs(error.barSpan.centre(), kTolerance));
}

TEST_CASE("a bar error's icon is above the wider side beside a first ending's label", "[chord-row-layout]")
{
    const Section section{.slots = {slot("C", kCommonTimeBarBeats), slot("G", 3 * kQuarter), slot("D", kQuarter)}};

    const auto error = layoutOf(withRepeat(section, {.bodySlotCount = 2, .firstEndingSlotCount = 1})).barErrors.at(0);

    CHECK_THAT(error.iconCentre, WithinAbs(error.barSpan.left + 3 * kBeatWidth / 2, kTolerance));
}

TEST_CASE("the end sign's area widens between ending brackets", "[chord-row-layout]")
{
    const auto layout =
        layoutWithWideEndSignArea(withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1}));

    REQUIRE(layout.repeatSigns);
    checkSpan(layout.repeatSigns->start.area, 0.0f, kSignWidth);
    checkSpan(layout.repeatSigns->end.area, kSignWidth + 3 * kBarWidth, kWideEndSignAreaWidth);
    checkSpan(layout.blocks[3], kSignWidth + 3 * kBarWidth + kWideEndSignAreaWidth, kBarWidth);
}

TEST_CASE("the end sign is drawn at the end of its wider area", "[chord-row-layout]")
{
    const auto layout =
        layoutWithWideEndSignArea(withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1}));

    checkSpan(drawnSignSpan(layout, layout.repeatSigns->end),
              kSignWidth + 3 * kBarWidth + kWideEndSignAreaWidth - kSignWidth, kSignWidth);
}

TEST_CASE("the last bracket starts after the end sign's wider area", "[chord-row-layout]")
{
    const auto layout =
        layoutWithWideEndSignArea(withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1}));

    REQUIRE(layout.endingBrackets);
    checkSpan(layout.endingBrackets->first, kSignWidth + 2 * kBarWidth, kBarWidth);
    checkSpan(layout.endingBrackets->last, kSignWidth + 3 * kBarWidth + kWideEndSignAreaWidth, kBarWidth);
}

TEST_CASE("without endings the end sign's area keeps its width", "[chord-row-layout]")
{
    const auto layout = layoutWithWideEndSignArea(middleBarsRepeated());

    checkSpan(layout.repeatSigns->end.area, kSignWidth + 3 * kBarWidth, kSignWidth);
}

TEST_CASE("the mouse maps to beats past a wider end sign's area", "[chord-row-layout]")
{
    const auto layout =
        layoutWithWideEndSignArea(withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1}));
    const float lastBarLeft = kSignWidth + 3 * kBarWidth + kWideEndSignAreaWidth;

    CHECK_THAT(beatsAt(layout, lastBarLeft + kBeatWidth), WithinAbs(3 * kCommonTimeBarBeats + 1, kTolerance));
    CHECK_THAT(beatsAt(layout, lastBarLeft - 1.0f), WithinAbs(3 * kCommonTimeBarBeats, kTolerance));
}

TEST_CASE("an insert left of the first ending's start goes before the ending", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1});
    const auto layout = layoutOf(section);
    const float firstEndingStart = layout.blocks[2].left;

    CHECK(insertDropAt(layout, firstEndingStart - 1.0f) == insertAt(2, SegmentSource::PreviousSlot));
    CHECK(gapAt(layout, section, firstEndingStart - 1.0f, kHitDistance) == insertAt(2, SegmentSource::PreviousSlot));
}

TEST_CASE("an insert right of the first ending's start goes inside the ending", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1});
    const auto layout = layoutOf(section);
    const float firstEndingStart = layout.blocks[2].left;

    CHECK(insertDropAt(layout, firstEndingStart + 1.0f) == insertAt(2));
    CHECK(gapAt(layout, section, firstEndingStart + 1.0f, kHitDistance) == insertAt(2));
}

TEST_CASE("an insert on either side of a line inside the repeat goes to one place", "[chord-row-layout]")
{
    const auto layout = layoutOf(withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1}));
    const float secondBarStart = layout.blocks[1].left;

    CHECK(insertDropAt(layout, secondBarStart - 1.0f) == insertAt(1));
    CHECK(insertDropAt(layout, secondBarStart + 1.0f) == insertAt(1));
}

TEST_CASE("the repeat count sits centred over the end sign", "[chord-row-layout]")
{
    const auto layout = layoutOf(middleBarsRepeated());

    checkSpan(repeatCountSpan(layout, kCountWidth, kCountWidth),
              3 * kBarWidth + kSignWidth + (kSignWidth - kCountWidth) / 2, kCountWidth);
}

TEST_CASE("the repeat count sits centred in the end sign's wider area", "[chord-row-layout]")
{
    const auto layout =
        layoutWithWideEndSignArea(withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1}));

    checkSpan(repeatCountSpan(layout, kCountWidth, kCountWidth),
              kSignWidth + 3 * kBarWidth + (kWideEndSignAreaWidth - kCountWidth) / 2, kCountWidth);
}

TEST_CASE("a wide repeat count grows left to keep clear of the next bar number", "[chord-row-layout]")
{
    const auto layout = layoutOf(middleBarsRepeated());
    const float maxRightOffset = 4.0f;
    const float wideCount = 2 * kCountWidth;

    checkSpan(repeatCountSpan(layout, wideCount, maxRightOffset),
              3 * kBarWidth + 2 * kSignWidth + maxRightOffset - wideCount, wideCount);
}

TEST_CASE("a section without a repeat has no repeat count", "[chord-row-layout]")
{
    CHECK_FALSE(repeatCountSpan(layoutOf(fourChords()), kCountWidth, kCountWidth).has_value());
}

TEST_CASE("the mouse on a repeat sign hits the sign before a chord's edge", "[chord-row-layout]")
{
    const auto section = middleBarsRepeated();
    const auto layout = layoutOf(section);
    const float endLeft = layout.repeatSigns->end.area.left;

    CHECK(hitAt(layout, section, endLeft + 1.0f, RowArea::Lane, {2}, kRowHitDistances) ==
          RowHit{.kind = RowHitKind::Sign, .index = 3});
    CHECK(hitAt(layout, section, layout.repeatSigns->start.area.left + kSignWidth / 2, RowArea::Lane, {},
                kRowHitDistances) == RowHit{.kind = RowHitKind::Sign, .index = 1});
}

TEST_CASE("chords after a repeat sign move right at full width", "[chord-row-layout]")
{
    const auto layout = layoutOf(middleBarsRepeated());

    checkSpan(layout.blocks[0], 0.0f, kBarWidth);
    checkSpan(layout.blocks[1], kBarWidth + kSignWidth, kBarWidth);
    checkSpan(layout.blocks[3], 3 * kBarWidth + 2 * kSignWidth, kBarWidth);
    CHECK_THAT(layout.sectionEnd, WithinAbs(4 * kBarWidth + 2 * kSignWidth, kTolerance));
}

TEST_CASE("bar lines move right with the repeat signs", "[chord-row-layout]")
{
    const auto bars = barLines(layoutOf(middleBarsRepeated()));

    REQUIRE(bars.size() >= 5);
    CHECK_THAT(bars[1].x, WithinAbs(kBarWidth + kSignWidth, kTolerance));
    CHECK_THAT(bars[3].x, WithinAbs(3 * kBarWidth + 2 * kSignWidth, kTolerance));
    CHECK_THAT(bars[4].x, WithinAbs(4 * kBarWidth + 2 * kSignWidth, kTolerance));
}

TEST_CASE("the playhead skips over a repeat sign's area", "[chord-row-layout]")
{
    const auto layout = layoutOf(middleBarsRepeated());

    CHECK_THAT(xAt(layout, kCommonTimeBarBeats), WithinAbs(kBarWidth + kSignWidth, kTolerance));
    CHECK_THAT(xAt(layout, 2 * kCommonTimeBarBeats), WithinAbs(2 * kBarWidth + kSignWidth, kTolerance));
}

TEST_CASE("scrolling to the playhead puts the playing chord at the left", "[chord-row-layout]")
{
    const auto layout = layoutOf(oneBarChords(kLongSection));
    constexpr double kMiddleOfThirdBar = 2.5 * kCommonTimeBarBeats;
    CHECK_THAT(scrolledToPlayhead(layout, kMiddleOfThirdBar, kViewWidth), WithinAbs(layout.blocks[2].left, kTolerance));
}

TEST_CASE("a playhead far into a wide chord goes to the left edge", "[chord-row-layout]")
{
    const auto layout = layoutOf({.slots = {slot("C", 4 * kCommonTimeBarBeats)}});
    constexpr double kLastBar = 3 * kCommonTimeBarBeats;
    CHECK_THAT(scrolledToPlayhead(layout, kLastBar, kViewWidth), WithinAbs(xAt(layout, kLastBar), kTolerance));
}

TEST_CASE("a repeat sign's area takes no beats", "[chord-row-layout]")
{
    const auto layout = layoutOf(middleBarsRepeated());

    CHECK_THAT(beatsAt(layout, kBarWidth + kSignWidth / 2), WithinAbs(kCommonTimeBarBeats, kTolerance));
    CHECK_THAT(beatsAt(layout, xAt(layout, 3.5 * kCommonTimeBarBeats)),
               WithinAbs(3.5 * kCommonTimeBarBeats, kTolerance));
}

TEST_CASE("a repeat sign stands in for the bar line after its area", "[chord-row-layout]")
{
    const auto layout = layoutOf(middleBarsRepeated());

    CHECK(signReplacesLineAt(layout, kBarWidth + kSignWidth));
    CHECK(signReplacesLineAt(layout, layout.sectionEnd - kBarWidth));
    CHECK_FALSE(signReplacesLineAt(layout, 2 * kBarWidth + kSignWidth));
}

TEST_CASE("a chord right after a repeat sign has no start edge", "[chord-row-layout]")
{
    const auto section = middleBarsRepeated();
    const auto layout = layoutOf(section);
    const float justInside = layout.blocks[1].left + 1.0f;

    CHECK(hitAt(layout, section, justInside, RowArea::Lane, {1}, kRowHitDistances) ==
          RowHit{.kind = RowHitKind::Block, .index = 1});
}

TEST_CASE("a drop on a start sign's area goes before the repeat", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = layoutOf(section);
    const float signLeft = layout.repeatSigns->start.area.left;
    const RowDrop before{.kind = DropKind::Insert, .index = 1, .segmentSource = SegmentSource::PreviousSlot};

    CHECK(replaceOrInsertDropAt(layout, section, signLeft + kSignWidth * 0.25f) == before);
    CHECK(replaceOrInsertDropAt(layout, section, signLeft + kSignWidth * 0.75f) == before);
}

TEST_CASE("a drop on an end sign's area goes after the repeat", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = layoutOf(section);
    const float signLeft = layout.repeatSigns->end.area.left;
    const RowDrop after{.kind = DropKind::Insert, .index = 3, .segmentSource = SegmentSource::NextSlot};

    CHECK(replaceOrInsertDropAt(layout, section, signLeft + kSignWidth * 0.25f) == after);
    CHECK(replaceOrInsertDropAt(layout, section, signLeft + kSignWidth * 0.75f) == after);
}

TEST_CASE("a drop on the edge of a repeat's first chord goes inside", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = layoutOf(section);

    CHECK(replaceOrInsertDropAt(layout, section, layout.blocks[1].left + kNearEdge) ==
          RowDrop{.kind = DropKind::Insert, .index = 1, .segmentSource = SegmentSource::NextSlot});
    CHECK(replaceOrInsertDropAt(layout, section, layout.blocks[0].right() - kNearEdge) ==
          RowDrop{.kind = DropKind::Insert, .index = 1, .segmentSource = SegmentSource::PreviousSlot});
}

TEST_CASE("a drop on the edge of a repeat's last chord goes inside", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = layoutOf(section);

    CHECK(replaceOrInsertDropAt(layout, section, layout.blocks[2].right() - kNearEdge) ==
          RowDrop{.kind = DropKind::Insert, .index = 3, .segmentSource = SegmentSource::PreviousSlot});
    CHECK(replaceOrInsertDropAt(layout, section, layout.blocks[3].left + kNearEdge) ==
          RowDrop{.kind = DropKind::Insert, .index = 3, .segmentSource = SegmentSource::NextSlot});
}

TEST_CASE("a drop at bar 1 goes before or inside a repeat that starts there", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 0, .bodySlotCount = 2});
    const auto layout = layoutOf(section);

    CHECK(insertDropAt(layout, kSignWidth * 0.75f) ==
          RowDrop{.kind = DropKind::Insert, .index = 0, .segmentSource = SegmentSource::PreviousSlot});
    CHECK(insertDropAt(layout, layout.blocks[0].left + kNearEdge) == RowDrop{.kind = DropKind::Insert, .index = 0});
}

TEST_CASE("a drop at the section's end goes inside or after a repeat there", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 2, .bodySlotCount = 2});
    const auto layout = layoutOf(section);
    const auto end = section.slots.size();

    CHECK(insertDropAt(layout, layout.sectionEnd - kSignWidth * 0.75f) ==
          RowDrop{.kind = DropKind::Insert, .index = end});
    CHECK(insertDropAt(layout, layout.blocks.back().right() - kNearEdge) ==
          RowDrop{.kind = DropKind::Insert, .index = end, .segmentSource = SegmentSource::PreviousSlot});
}

TEST_CASE("the left half of the end sign adds inside the repeat", "[chord-row-layout]")
{
    const auto section = middleBarsRepeated();
    const auto layout = layoutOf(section);
    const auto& sign = layout.repeatSigns->end;

    CHECK(gapAt(layout, section, sign.area.left + kSignWidth / 4, kHitDistance) ==
          insertAt(3, SegmentSource::PreviousSlot));
    CHECK(gapAt(layout, section, sign.area.left - kHitDistance, kHitDistance) ==
          insertAt(3, SegmentSource::PreviousSlot));
}

TEST_CASE("the right half of the end sign adds after the repeat", "[chord-row-layout]")
{
    const auto section = middleBarsRepeated();
    const auto layout = layoutOf(section);
    const auto& sign = layout.repeatSigns->end;

    CHECK(gapAt(layout, section, sign.area.left + kSignWidth * 3 / 4, kHitDistance) == insertAt(3));
    CHECK(gapAt(layout, section, sign.area.left + kSignWidth + kHitDistance, kHitDistance) == insertAt(3));
}

TEST_CASE("the end sign's wider area splits inserts at the drawn sign's centre", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1});
    const auto layout = layoutWithWideEndSignArea(section);
    const auto& area = layout.repeatSigns->end.area;
    const float drawnSignCentre = area.right() - kSignWidth / 2;

    CHECK(gapAt(layout, section, area.left + 1.0f, kHitDistance) == insertAt(3, SegmentSource::PreviousSlot));
    CHECK(gapAt(layout, section, drawnSignCentre - 1.0f, kHitDistance) == insertAt(3, SegmentSource::PreviousSlot));
    CHECK(gapAt(layout, section, drawnSignCentre + 1.0f, kHitDistance) == insertAt(3));
}

TEST_CASE("the halves of the start sign add before and inside the repeat", "[chord-row-layout]")
{
    const auto section = middleBarsRepeated();
    const auto layout = layoutOf(section);
    const auto& sign = layout.repeatSigns->start;

    CHECK(gapAt(layout, section, sign.area.left + kSignWidth / 4, kHitDistance) ==
          insertAt(1, SegmentSource::PreviousSlot));
    CHECK(gapAt(layout, section, sign.area.left + kSignWidth * 3 / 4, kHitDistance) == insertAt(1));
}

TEST_CASE("a repeat around the first chord offers both sides of its signs", "[chord-row-layout]")
{
    const auto section = withRepeat(Section{.slots = {slot("C", kCommonTimeBarBeats)}}, {.bodySlotCount = 1});
    const auto layout = layoutOf(section);

    CHECK(gapAt(layout, section, kSignWidth / 4, kHitDistance) == insertAt(0, SegmentSource::PreviousSlot));
    CHECK(gapAt(layout, section, layout.repeatSigns->end.area.left + kSignWidth / 4, kHitDistance) ==
          insertAt(1, SegmentSource::PreviousSlot));
}

TEST_CASE("the insert line stands on the side of the sign a drop goes on", "[chord-row-layout]")
{
    const auto layout = layoutOf(middleBarsRepeated());
    const auto& sign = layout.repeatSigns->start;

    CHECK(lineAt(layout, insertAt(1, SegmentSource::PreviousSlot)).centre < glyphLeft(sign));
    CHECK(lineAt(layout, insertAt(1)).centre > glyphRight(sign));
}

TEST_CASE("the insert line for a sign area drop stands outside the sign", "[chord-row-layout]")
{
    const auto layout = layoutOf(middleBarsRepeated());
    const auto& start = layout.repeatSigns->start;
    const auto& end = layout.repeatSigns->end;

    CHECK(lineAt(layout, insertDropAt(layout, start.area.left + kSignWidth / 2)).centre < glyphLeft(start));
    CHECK(lineAt(layout, insertDropAt(layout, end.area.left + kSignWidth / 2)).centre > glyphRight(end));
}

TEST_CASE("the insert line between two chords has equal gaps to both", "[chord-row-layout]")
{
    const auto layout = layoutOf(fourChords());
    const auto line = lineAt(layout, insertAt(2));

    const auto gaps = gapsAround(line, 2 * kBarWidth - kInset, 2 * kBarWidth + kInset);

    CHECK_THAT(line.centre, WithinAbs(2 * kBarWidth, kTolerance));
    CHECK_THAT(gaps.left, WithinAbs(kGap, kTolerance));
    CHECK_THAT(gaps.right, WithinAbs(kGap, kTolerance));
}

TEST_CASE("the insert line inside the end sign keeps equal gaps", "[chord-row-layout]")
{
    const auto layout = layoutOf(middleBarsRepeated());
    const auto& sign = layout.repeatSigns->end;
    const auto line = lineAt(layout, insertAt(3, SegmentSource::PreviousSlot));
    const auto gaps = gapsAround(line, sign.area.left - kInset, glyphLeft(sign));

    CHECK_THAT(gaps.left, WithinAbs(kGap, kTolerance));
    CHECK_THAT(gaps.right, WithinAbs(kGap, kTolerance));
}

TEST_CASE("the insert line after the end sign keeps equal gaps", "[chord-row-layout]")
{
    const auto layout = layoutOf(middleBarsRepeated());
    const auto& sign = layout.repeatSigns->end;
    const auto line = lineAt(layout, insertAt(3));
    const auto gaps = gapsAround(line, glyphRight(sign), sign.area.left + kSignWidth + kInset);

    CHECK_THAT(gaps.left, WithinAbs(kGap, kTolerance));
    CHECK_THAT(gaps.right, WithinAbs(kGap, kTolerance));
}

TEST_CASE("the insert line inside a wider end sign's area keeps equal gaps", "[chord-row-layout]")
{
    const auto layout =
        layoutWithWideEndSignArea(withRepeat(fourChords(), {.bodySlotCount = 2, .firstEndingSlotCount = 1}));
    const auto& sign = layout.repeatSigns->end;
    const auto line = lineAt(layout, insertAt(3, SegmentSource::PreviousSlot));
    const auto gaps = gapsAround(line, sign.area.left - kInset, glyphLeft(sign));

    CHECK_THAT(gaps.left, WithinAbs(gaps.right, kTolerance));
    CHECK(gaps.left >= kGap);
}

TEST_CASE("the insert line moves nothing when the gaps are wide enough", "[chord-row-layout]")
{
    const auto layout = layoutOf(fourChords());
    const auto line =
        insertLineAt(layout, insertAt(2), {.lineWidth = kLineWidth, .gap = kGap, .blockInset = kGap + kLineWidth});

    CHECK_THAT(line.leftShift, WithinAbs(0.0f, kTolerance));
    CHECK_THAT(line.rightShift, WithinAbs(0.0f, kTolerance));
}

TEST_CASE("the last chord in a repeat moves just outside it from the sign", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = layoutOf(section);
    const float signLeft = layout.repeatSigns->end.area.left;

    CHECK(draggedSlotDropAt(layout, section, 2, signLeft + kSignWidth / 2, kMoving) ==
          RowDrop{.kind = DropKind::Insert, .index = 3, .segmentSource = SegmentSource::NextSlot});
    CHECK_FALSE(draggedSlotDropAt(layout, section, 2, layout.blocks[2].right() - kNearEdge, kMoving).has_value());
}

TEST_CASE("the first chord in a repeat moves just before it from the sign", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = layoutOf(section);
    const float signLeft = layout.repeatSigns->start.area.left;

    CHECK(draggedSlotDropAt(layout, section, 1, signLeft + kSignWidth / 2, kMoving) ==
          RowDrop{.kind = DropKind::Insert, .index = 1, .segmentSource = SegmentSource::PreviousSlot});
    CHECK_FALSE(draggedSlotDropAt(layout, section, 1, layout.blocks[1].left + kNearEdge, kMoving).has_value());
}

TEST_CASE("an ending's only chord dropped beside itself has no drop", "[chord-row-layout]")
{
    const Repeat repeat{.bodySlotCount = 2, .firstEndingSlotCount = 1};

    for (const auto& section : shortAndFullSectionsWith(repeat))
    {
        const auto layout = layoutOf(section);
        const auto& block = layout.blocks[2];
        const auto& endSignArea = layout.repeatSigns->end.area;

        for (const float x :
             {block.left - 1.0f, block.left + 1.0f, block.right() - kNearEdge, endSignArea.left + kSignWidth * 3 / 4})
        {
            CHECK_FALSE(draggedSlotDropAt(layout, section, 2, x, kMoving).has_value());
        }
    }
}

TEST_CASE("several chords dropped on their own place have no drop", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);
    const std::vector<std::size_t> middleChords{1, 2};

    for (const float bars : {1.1f, 2.0f, 2.9f})
    {
        CHECK_FALSE(movedSlotsDropAt(layout, section, middleChords, kBarWidth * bars).has_value());
    }
    CHECK(movedSlotsDropAt(layout, section, middleChords, kBarWidth * 4) == insertAt(4));
}

TEST_CASE("all chords of a repeat have no drop on its signs", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = layoutOf(section);
    const std::vector<std::size_t> repeatChords{1, 2};

    for (const auto& sign : {layout.repeatSigns->start, layout.repeatSigns->end})
    {
        CHECK_FALSE(movedSlotsDropAt(layout, section, repeatChords, sign.area.centre()).has_value());
    }
}

TEST_CASE("a body's only chord dropped beside the first ending's start has no drop", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 1, .firstEndingSlotCount = 1});
    const auto layout = layoutOf(section);
    const float firstEndingStart = layout.blocks[2].left;

    CHECK_FALSE(draggedSlotDropAt(layout, section, 1, firstEndingStart - kNearEdge, kMoving).has_value());
    CHECK_FALSE(draggedSlotDropAt(layout, section, 1, firstEndingStart + kNearEdge, kMoving).has_value());
}

TEST_CASE("the brackets follow an end sign held further right", "[chord-row-layout]")
{
    const auto section = withRepeat(oneBarChords(kLongSection), {.bodySlotCount = 2, .firstEndingSlotCount = 1});
    const auto layout = signMoveLayout(section, {.kind = SignKind::RepeatEnd, .index = 4});

    REQUIRE(layout.endingBrackets);
    checkSpan(layout.endingBrackets->first, kSignWidth + 2 * kBarWidth, 2 * kBarWidth + kSignWidth);
    checkSpan(layout.endingBrackets->last, 3 * kSignWidth + 4 * kBarWidth, 2 * kBarWidth);
}

TEST_CASE("the brackets follow an end sign held inside the first ending", "[chord-row-layout]")
{
    const auto section = withRepeat(oneBarChords(kLongSection), {.bodySlotCount = 1, .firstEndingSlotCount = 3});
    const auto layout = signMoveLayout(section, {.kind = SignKind::RepeatEnd, .index = 2});

    REQUIRE(layout.endingBrackets);
    checkSpan(layout.endingBrackets->first, kSignWidth + kBarWidth, kBarWidth);
    checkSpan(layout.endingBrackets->last, 2 * kSignWidth + 2 * kBarWidth, kBarWidth);
}

TEST_CASE("the brackets stay when the held end sign would remove the endings", "[chord-row-layout]")
{
    const auto section = withRepeat(oneBarChords(kLongSection), {.bodySlotCount = 2, .firstEndingSlotCount = 1});
    const auto layout = signMoveLayout(section, {.kind = SignKind::RepeatEnd, .index = 2});

    REQUIRE(layout.endingBrackets);
    checkSpan(layout.endingBrackets->first, 2 * kSignWidth + 2 * kBarWidth, kBarWidth);
    checkSpan(layout.endingBrackets->last, 3 * kSignWidth + 3 * kBarWidth, kBarWidth);
}

TEST_CASE("only a held end sign that removes the endings marks the brackets removed", "[chord-row-layout]")
{
    const auto section = withRepeat(oneBarChords(kLongSection), {.bodySlotCount = 2, .firstEndingSlotCount = 1});
    const auto ontoTheStart = signMoveLayout(section, {.kind = SignKind::RepeatEnd, .index = 2});
    const auto furtherRight = signMoveLayout(section, {.kind = SignKind::RepeatEnd, .index = 4});

    CHECK(ontoTheStart.endingBrackets->heldSignRemovesEndings);
    CHECK_FALSE(furtherRight.endingBrackets->heldSignRemovesEndings);
}

TEST_CASE("the brackets stay while the start sign is held elsewhere", "[chord-row-layout]")
{
    const auto section =
        withRepeat(oneBarChords(kLongSection), {.startSlot = 1, .bodySlotCount = 2, .firstEndingSlotCount = 1});
    const auto layout = signMoveLayout(section, {.kind = SignKind::RepeatStart, .index = 0});

    REQUIRE(layout.endingBrackets);
    checkSpan(layout.endingBrackets->first, 2 * kSignWidth + 3 * kBarWidth, kBarWidth);
    checkSpan(layout.endingBrackets->last, 3 * kSignWidth + 4 * kBarWidth, kBarWidth);
    CHECK_FALSE(layout.endingBrackets->heldSignRemovesEndings);
}

TEST_CASE("a moved sign opens its area and keeps its old one", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = signMoveLayout(section, {.kind = SignKind::RepeatEnd, .index = 4});

    REQUIRE(layout.repeatSigns);
    CHECK(layout.repeatSigns->end.index == 3);
    REQUIRE(layout.heldSign);
    CHECK(layout.heldSign->index == 4);
    checkSpan(layout.blocks[3], 3 * kBarWidth + 2 * kSignWidth, kBarWidth);
    CHECK_THAT(layout.heldSign->area.left, WithinAbs(4 * kBarWidth + 2 * kSignWidth, kTolerance));
    CHECK_THAT(layout.sectionEnd, WithinAbs(4 * kBarWidth + 3 * kSignWidth, kTolerance));
}

TEST_CASE("a start sign held at an earlier bar keeps the bars at their beats", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = signMoveLayout(section, {.kind = SignKind::RepeatStart, .index = 0});
    const float firstBarMiddle = layout.blocks[0].left + kBarWidth / 2;

    CHECK_THAT(beatsAt(layout, firstBarMiddle), WithinAbs(kCommonTimeBarBeats / 2, kTolerance));
}

TEST_CASE("a sign held at a bar line clears its bar error", "[chord-row-layout]")
{
    const auto section =
        withRepeat({.slots = {slot("C", kCommonTimeBarBeats), slot("G", kHalfBar), slot("Am", kHalfBar)}},
                   {.startSlot = 0, .bodySlotCount = 2});

    CHECK(barNumbersWithErrors(signMoveLayout(section, {.kind = SignKind::RepeatEnd, .index = 2})) == std::vector{2});
    CHECK(signMoveLayout(section, {.kind = SignKind::RepeatEnd, .index = 3}).barErrors.empty());
}

TEST_CASE("a held sign leaves the other sign's bar error", "[chord-row-layout]")
{
    const auto section = withRepeat({.slots = {slot("C", kHalfBar), slot("G", kHalfBar),
                                               slot("Am", kCommonTimeBarBeats), slot("D", kCommonTimeBarBeats)}},
                                    {.startSlot = 1, .bodySlotCount = 2});

    CHECK(barNumbersWithErrors(signMoveLayout(section, {.kind = SignKind::RepeatEnd, .index = 4})) == std::vector{1});
}

TEST_CASE("a sign held over its own place leaves the layout as it is", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = signMoveLayout(section, {.kind = SignKind::RepeatStart, .index = 1});

    CHECK_FALSE(layout.heldSign);
    CHECK_THAT(layout.sectionEnd, WithinAbs(layoutOf(middleBarsRepeated()).sectionEnd, kTolerance));
}
