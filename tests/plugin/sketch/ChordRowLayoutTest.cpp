// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ChordRowLayout.h"

#include "SketchTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using namespace guitarcomposer::sketch;
using namespace testdata;
using Catch::Matchers::WithinAbs;

namespace
{

constexpr float kBeatWidth = 36.0f;
constexpr float kBarWidth = 144.0f;
constexpr float kSignWidth = 24.0f;
constexpr float kVisible = 1200.0f;
constexpr double kEighth = 0.5;
constexpr double kQuarter = 1.0;
constexpr double kSixteenth = 0.25;
constexpr float kReach = 6.0f;
constexpr float kLabelWidth = 90.0f;
constexpr float kTolerance = 0.001f;
constexpr std::size_t kLongSection = 16;
constexpr bool kMoving = false;
constexpr bool kCopying = true;

ChordRowLayout layoutOf(const Section& section, const double grid = kEighth)
{
    return layoutChordRow(section, kCommonTime, grid, {.beatWidth = kBeatWidth, .signWidth = kSignWidth}, kVisible);
}

Section restBetweenChords()
{
    return {.slots = {slot("C", kCommonTimeBar), noChord(kCommonTimeBar), slot("G", kCommonTimeBar)}};
}

Section sixteenthBetweenChords()
{
    return {.slots = {slot("C", kCommonTimeBar), slot("G", kSixteenth), slot("D", kCommonTimeBar)}};
}

void checkSpan(const std::optional<RowSpan>& span, const float left, const float width)
{
    REQUIRE(span.has_value());
    CHECK_THAT(span->left, WithinAbs(left, kTolerance));
    CHECK_THAT(span->width, WithinAbs(width, kTolerance));
}

std::vector<RowLine> barLines(const ChordRowLayout& layout)
{
    std::vector<RowLine> bars;
    for (const auto& line : linesBetween(layout, 0.0f, layout.width))
    {
        if (line.bar > 0)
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
        if (line.bar == 0 && line.x < x)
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

TEST_CASE("the ghost chord is one bar after the last chord", "[chord-row-layout]")
{
    checkSpan(layoutOf(fourChords()).ghost, 4 * kBarWidth, kBarWidth);
}

TEST_CASE("an empty section puts the ghost chord in bar 1", "[chord-row-layout]")
{
    checkSpan(layoutOf(Section{}).ghost, 0.0f, kBarWidth);
}

TEST_CASE("a full section has no ghost chord", "[chord-row-layout]")
{
    Section section;
    section.slots.assign(kMaxSlotsPerSection, slot("C", 1.0));
    CHECK_FALSE(layoutOf(section).ghost.has_value());
}

TEST_CASE("the row fills the view and runs one bar past the ghost", "[chord-row-layout]")
{
    CHECK_THAT(layoutOf(fourChords()).width, WithinAbs(kVisible, kTolerance));

    Section longSection;
    longSection.slots.assign(kLongSection, slot("C", kCommonTimeBar));
    CHECK_THAT(layoutOf(longSection).width, WithinAbs((kLongSection + 2) * kBarWidth, kTolerance));
}

TEST_CASE("bar lines follow a three four section meter", "[chord-row-layout]")
{
    auto section = fourChords();
    section.meter = analysis::Meter{{{.numerator = 3, .denominator = 4}}};

    const auto layout = layoutOf(section);
    const auto bars = barLines(layout);

    REQUIRE(bars.size() >= 3);
    for (std::size_t index = 0; index < 3; ++index)
    {
        CHECK_THAT(bars[index].x, WithinAbs(static_cast<float>(index) * 3 * kBeatWidth, kTolerance));
        CHECK(bars[index].bar == static_cast<std::int32_t>(index) + 1);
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
    CHECK(lines.front().bar == 0);
    CHECK_THAT(lines[2].x, WithinAbs(3 * kBarWidth, kTolerance));
    CHECK(lines[2].bar == 4);
    CHECK_THAT(lines.back().x, WithinAbs(3.5f * kBarWidth, kTolerance));
}

TEST_CASE("lines from the middle of a three four row start at its bar", "[chord-row-layout]")
{
    auto section = fourChords();
    section.meter = analysis::Meter{{{.numerator = 3, .denominator = 4}}};
    const auto layout = layoutOf(section, kQuarter);

    const auto lines = linesBetween(layout, 7 * kBeatWidth, 10 * kBeatWidth);

    REQUIRE(lines.size() == 4);
    CHECK_THAT(lines[2].x, WithinAbs(9 * kBeatWidth, kTolerance));
    CHECK(lines[2].bar == 4);
}

TEST_CASE("x and beats convert both ways", "[chord-row-layout]")
{
    CHECK_THAT(beatsAt(layoutOf(fourChords()), 180.0f), WithinAbs(5.0, kTolerance));
}

TEST_CASE("a gap is found only near a boundary between chords", "[chord-row-layout]")
{
    const auto layout = layoutOf(fourChords());
    CHECK(gapAt(layout, kBarWidth + 2, kReach) == 1);
    CHECK_FALSE(gapAt(layout, kBarWidth / 2, kReach).has_value());
    CHECK_FALSE(gapAt(layout, 0.0f, kReach).has_value());
    CHECK_FALSE(gapAt(layout, 4 * kBarWidth, kReach).has_value());
}

TEST_CASE("a copy lands on the nearest boundary counted with the original", "[chord-row-layout]")
{
    const auto layout = layoutOf(fourChords());
    CHECK(insertBoundaryAt(layout, 430.0f) == 3);
    CHECK(insertBoundaryAt(layout, 150.0f) == 1);
}

TEST_CASE("the selected chord's edges reach both sides of a boundary", "[chord-row-layout]")
{
    const auto layout = layoutOf(fourChords());
    const RowReach reach{.addButton = kReach, .edge = kReach};
    CHECK(hitAt(layout, 2 * kBarWidth - 1, RowBand::Chords, 1, reach) == RowTarget{.hit = RowHit::EndEdge, .index = 1});
    CHECK(hitAt(layout, 2 * kBarWidth + 1, RowBand::Chords, 1, reach) == RowTarget{.hit = RowHit::EndEdge, .index = 1});
    CHECK(hitAt(layout, kBarWidth + 1, RowBand::Chords, 1, reach) == RowTarget{.hit = RowHit::StartEdge, .index = 1});
    CHECK(hitAt(layout, kBarWidth - 1, RowBand::Chords, 1, reach) == RowTarget{.hit = RowHit::StartEdge, .index = 1});
}

TEST_CASE("an unselected chord has no edges", "[chord-row-layout]")
{
    const auto layout = layoutOf(fourChords());
    CHECK(hitAt(layout, 2 * kBarWidth - 1, RowBand::Chords, std::nullopt, {.addButton = kReach, .edge = kReach}) ==
          RowTarget{.hit = RowHit::Block, .index = 1});
}

TEST_CASE("gaps are hit only in the ruler", "[chord-row-layout]")
{
    const auto layout = layoutOf(fourChords());
    const RowReach reach{.addButton = kReach, .edge = kReach};
    CHECK(hitAt(layout, 2 * kBarWidth + 1, RowBand::Ruler, 1, reach) == RowTarget{.hit = RowHit::Gap, .index = 2});
    CHECK(hitAt(layout, kBarWidth / 2, RowBand::Ruler, std::nullopt, reach) == RowTarget{});
}

TEST_CASE("the first chord has no start edge", "[chord-row-layout]")
{
    const auto layout = layoutOf(fourChords());
    CHECK(hitAt(layout, 1.0f, RowBand::Chords, 0, {.addButton = kReach, .edge = kReach}) ==
          RowTarget{.hit = RowHit::Block, .index = 0});
}

TEST_CASE("a short selected chord offers its nearer edge", "[chord-row-layout]")
{
    const Section section{.slots = {slot("C", kCommonTimeBar), slot("G", kEighth), slot("D", kCommonTimeBar)}};
    const auto layout = layoutOf(section);
    const float start = kBarWidth;
    const float width = kBeatWidth / 2;
    const RowReach reach{.addButton = kReach, .edge = kReach};
    CHECK(hitAt(layout, start + 2, RowBand::Chords, 1, reach) == RowTarget{.hit = RowHit::StartEdge, .index = 1});
    CHECK(hitAt(layout, start + width - 2, RowBand::Chords, 1, reach) == RowTarget{.hit = RowHit::EndEdge, .index = 1});
}

TEST_CASE("a long chord's edges reach no further than the limit", "[chord-row-layout]")
{
    const auto layout = layoutOf(fourChords());
    const RowReach reach{.addButton = kReach, .edge = kReach};
    const auto hit = [&](const float x) { return hitAt(layout, x, RowBand::Chords, 1, reach); };

    CHECK(hit(kBarWidth + kReach + 1) == RowTarget{.hit = RowHit::Block, .index = 1});
    CHECK(hit(2 * kBarWidth - kReach - 1) == RowTarget{.hit = RowHit::Block, .index = 1});
}

TEST_CASE("a long chord's edges reach a quarter of a narrow neighbour", "[chord-row-layout]")
{
    const auto layout = layoutOf(sixteenthBetweenChords());
    const float start = kBarWidth;
    const float width = kBeatWidth / 4;
    const float end = start + width;
    const float quarter = width / 4;
    const RowReach reach{.addButton = kReach, .edge = kReach};
    const auto hit = [&](const float x, const std::size_t selected)
    { return hitAt(layout, x, RowBand::Chords, selected, reach); };

    CHECK(hit(start - kReach + kTolerance, 0) == RowTarget{.hit = RowHit::EndEdge, .index = 0});
    CHECK(hit(start + quarter - kTolerance, 0) == RowTarget{.hit = RowHit::EndEdge, .index = 0});
    CHECK(hit(start + quarter + kTolerance, 0) == RowTarget{.hit = RowHit::Block, .index = 1});
    CHECK(hit(end - quarter - kTolerance, 2) == RowTarget{.hit = RowHit::Block, .index = 1});
    CHECK(hit(end - quarter + kTolerance, 2) == RowTarget{.hit = RowHit::StartEdge, .index = 2});
    CHECK(hit(end + kReach - kTolerance, 2) == RowTarget{.hit = RowHit::StartEdge, .index = 2});
}

TEST_CASE("a narrow chord's edges reach a quarter of its width", "[chord-row-layout]")
{
    const auto layout = layoutOf(sixteenthBetweenChords());
    const float start = kBarWidth;
    const float width = kBeatWidth / 4;
    const float quarter = width / 4;
    const RowReach reach{.addButton = kReach, .edge = kReach};
    const auto hit = [&](const float x) { return hitAt(layout, x, RowBand::Chords, 1, reach); };

    CHECK(hit(start - quarter + kTolerance) == RowTarget{.hit = RowHit::StartEdge, .index = 1});
    CHECK(hit(start + quarter - kTolerance) == RowTarget{.hit = RowHit::StartEdge, .index = 1});
    CHECK(hit(start + width / 2) == RowTarget{.hit = RowHit::Block, .index = 1});
    CHECK(hit(start + width - quarter + kTolerance) == RowTarget{.hit = RowHit::EndEdge, .index = 1});
    CHECK(hit(start + width + quarter - kTolerance) == RowTarget{.hit = RowHit::EndEdge, .index = 1});
    CHECK(hit(start - quarter - kTolerance) == RowTarget{.hit = RowHit::Block, .index = 0});
    CHECK(hit(start + width + quarter + kTolerance) == RowTarget{.hit = RowHit::Block, .index = 2});
}

TEST_CASE("the nearest boundary in reach takes the gap", "[chord-row-layout]")
{
    Section section;
    section.slots.assign(4, slot("C", kSixteenth));
    const auto layout = layoutOf(section);
    const float width = kBeatWidth / 4;

    CHECK(gapAt(layout, 2 * width - 1, width) == 2);
    CHECK(gapAt(layout, 3 * width - 1, 2 * width) == 3);
    CHECK(gapAt(layout, 2 * width - 1, 2 * width) == 2);
}

TEST_CASE("blocks and the ghost chord are hit away from boundaries", "[chord-row-layout]")
{
    const auto layout = layoutOf(fourChords());
    const RowReach reach{.addButton = kReach, .edge = kReach};
    CHECK(hitAt(layout, kBarWidth / 2, RowBand::Chords, std::nullopt, reach) ==
          RowTarget{.hit = RowHit::Block, .index = 0});
    CHECK(hitAt(layout, 4.5f * kBarWidth, RowBand::Chords, std::nullopt, reach) ==
          RowTarget{.hit = RowHit::Ghost, .index = 4});
    CHECK(hitAt(layout, 7 * kBarWidth, RowBand::Chords, std::nullopt, reach) == RowTarget{});
}

TEST_CASE("a full section offers no gap", "[chord-row-layout]")
{
    Section section;
    section.slots.assign(kMaxSlotsPerSection, slot("C", 1.0));
    const auto layout = layoutOf(section);
    CHECK_FALSE(gapAt(layout, kBeatWidth, kReach).has_value());
    CHECK(hitAt(layout, kBeatWidth, RowBand::Ruler, std::nullopt, {.addButton = kReach, .edge = kReach}) ==
          RowTarget{});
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

TEST_CASE("a chord moved later pulls the chords it passes forward", "[chord-row-layout]")
{
    const std::vector<std::size_t> removed{0};

    CHECK(indexAfterDrop(1, removed, 2, 1) == 0);
    CHECK(indexAfterDrop(2, removed, 2, 1) == 1);
    CHECK(indexAfterDrop(3, removed, 2, 1) == 3);
}

TEST_CASE("a chord moved earlier pushes the chords it passes back", "[chord-row-layout]")
{
    const std::vector<std::size_t> removed{3};

    CHECK(indexAfterDrop(0, removed, 1, 1) == 0);
    CHECK(indexAfterDrop(1, removed, 1, 1) == 2);
    CHECK(indexAfterDrop(2, removed, 1, 1) == 3);
}

TEST_CASE("a chord that leaves a rest pushes back everything after its landing", "[chord-row-layout]")
{
    CHECK(indexAfterDrop(0, {}, 3, 1) == 0);
    CHECK(indexAfterDrop(2, {}, 3, 1) == 2);
    CHECK(indexAfterDrop(3, {}, 3, 1) == 4);
}

TEST_CASE("chords moved together close the gaps they leave", "[chord-row-layout]")
{
    const std::vector<std::size_t> removed{0, 2};
    constexpr std::size_t kLanded = 2;

    CHECK(indexAfterDrop(1, removed, kLanded, removed.size()) == 0);
    CHECK(indexAfterDrop(3, removed, kLanded, removed.size()) == 1);
    CHECK(indexAfterDrop(4, removed, kLanded, removed.size()) == 4);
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

    CHECK(dropTargetAt(layout, section, kBarWidth * 1.2f) == RowDrop{.kind = DropKind::Replace, .index = 1});
    CHECK(dropTargetAt(layout, section, kBarWidth * 1.8f) == RowDrop{.kind = DropKind::Replace, .index = 1});
}

TEST_CASE("a drop near a chord edge inserts there", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);

    CHECK(dropTargetAt(layout, section, kBarWidth * 1.2f) == RowDrop{.kind = DropKind::Insert, .index = 1});
    CHECK(dropTargetAt(layout, section, kBarWidth * 1.8f) == RowDrop{.kind = DropKind::Insert, .index = 2});
}

TEST_CASE("a drop on the middle of a chord replaces it", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);

    for (const float bars : {1.3f, 1.5f, 1.7f})
    {
        CHECK(dropTargetAt(layout, section, kBarWidth * bars) == RowDrop{.kind = DropKind::Replace, .index = 1});
    }
}

TEST_CASE("a long chord's edge zone is one beat wide", "[chord-row-layout]")
{
    const Section section{.slots = {slot("C", 4 * kCommonTimeBar)}};
    const auto layout = layoutOf(section);

    CHECK(dropTargetAt(layout, section, kBeatWidth * 0.9f) == RowDrop{.kind = DropKind::Insert, .index = 0});
    CHECK(dropTargetAt(layout, section, kBeatWidth * 1.1f) == RowDrop{.kind = DropKind::Replace, .index = 0});
    CHECK(dropTargetAt(layout, section, kBeatWidth * 14.9f) == RowDrop{.kind = DropKind::Replace, .index = 0});
    CHECK(dropTargetAt(layout, section, kBeatWidth * 15.1f) == RowDrop{.kind = DropKind::Insert, .index = 1});
}

TEST_CASE("a two-beat chord's edge zone is a quarter of its width", "[chord-row-layout]")
{
    const Section section{.slots = {slot("C", kCommonTimeBar / 2)}};
    const auto layout = layoutOf(section);
    const float width = layout.blocks.front().width;

    CHECK(dropTargetAt(layout, section, width * 0.2f) == RowDrop{.kind = DropKind::Insert, .index = 0});
    CHECK(dropTargetAt(layout, section, width * 0.3f) == RowDrop{.kind = DropKind::Replace, .index = 0});
}

TEST_CASE("a short chord can still be replaced", "[chord-row-layout]")
{
    const Section section{.slots = {slot("C", kCommonTimeBar), slot("G", kEighth), slot("D", kCommonTimeBar)}};
    const auto layout = layoutOf(section);
    const auto& shortBlock = layout.blocks[1];
    const float middle = shortBlock.left + shortBlock.width / 2;

    CHECK(dropTargetAt(layout, section, middle) == RowDrop{.kind = DropKind::Replace, .index = 1});
    CHECK(dropTargetAt(layout, section, shortBlock.left + 2) == RowDrop{.kind = DropKind::Insert, .index = 1});
    CHECK(dropTargetAt(layout, section, shortBlock.right() - 2) == RowDrop{.kind = DropKind::Insert, .index = 2});
}

TEST_CASE("a full section's chords can be replaced", "[chord-row-layout]")
{
    const auto section = fullSection();

    CHECK(dropTargetAt(layoutOf(section), section, kBeatWidth * 1.5f) ==
          RowDrop{.kind = DropKind::Replace, .index = 1});
}

TEST_CASE("a drop past the end inserts at the end", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);

    CHECK(dropTargetAt(layout, section, layout.sectionEnd + kBarWidth * 2.0f) ==
          RowDrop{.kind = DropKind::Insert, .index = section.slots.size()});
}

TEST_CASE("a file drop inserts at the nearest boundary even over a rest", "[chord-row-layout]")
{
    const auto section = restBetweenChords();
    const auto layout = layoutOf(section);

    CHECK(insertBoundaryAt(layout, kBarWidth * 1.2f) == 1);
    CHECK(insertBoundaryAt(layout, kBarWidth * 1.8f) == 2);
}

TEST_CASE("a copy dragged to the middle of a chord replaces it", "[chord-row-layout]")
{
    const auto section = fourChords();

    CHECK(slotDropAt(layoutOf(section), section, 0, kBarWidth * 2.5f, kCopying) ==
          RowDrop{.kind = DropKind::Replace, .index = 2});
}

TEST_CASE("a chord moved over the middle of another lands at its nearer edge", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);

    CHECK(slotDropAt(layout, section, 0, kBarWidth * 2.4f, kMoving) == RowDrop{.kind = DropKind::Insert, .index = 1});
    CHECK(slotDropAt(layout, section, 0, kBarWidth * 2.6f, kMoving) == RowDrop{.kind = DropKind::Insert, .index = 2});
    CHECK(slotDropAt(layout, section, 3, kBarWidth * 1.4f, kMoving) == RowDrop{.kind = DropKind::Insert, .index = 1});
}

TEST_CASE("a chord moved onto a rest replaces it", "[chord-row-layout]")
{
    const auto section = restBetweenChords();

    CHECK(slotDropAt(layoutOf(section), section, 0, kBarWidth * 1.5f, kMoving) ==
          RowDrop{.kind = DropKind::Replace, .index = 1});
}

TEST_CASE("a chord dragged to a later edge counts it as taken out", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);

    CHECK(slotDropAt(layout, section, 0, kBarWidth * 3, kMoving) == RowDrop{.kind = DropKind::Insert, .index = 2});
    CHECK(slotDropAt(layout, section, 0, kBarWidth * 3, kCopying) == RowDrop{.kind = DropKind::Insert, .index = 3});
}

TEST_CASE("a chord dropped on its own place has no drop", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);

    for (const float bars : {1.1f, 1.5f, 1.9f})
    {
        CHECK_FALSE(slotDropAt(layout, section, 1, kBarWidth * bars, kMoving).has_value());
    }
}

TEST_CASE("a copy on its own middle has no drop", "[chord-row-layout]")
{
    const auto section = fourChords();
    const auto layout = layoutOf(section);

    CHECK_FALSE(slotDropAt(layout, section, 1, kBarWidth * 1.5f, kCopying).has_value());
    CHECK(slotDropAt(layout, section, 1, kBarWidth * 1.1f, kCopying) == RowDrop{.kind = DropKind::Insert, .index = 1});
}

TEST_CASE("a rest dragged over itself has no drop", "[chord-row-layout]")
{
    const auto section = restBetweenChords();
    const auto layout = layoutOf(section);

    for (const float bars : {1.1f, 1.5f})
    {
        CHECK_FALSE(slotDropAt(layout, section, 1, kBarWidth * bars, kMoving).has_value());
        CHECK_FALSE(slotDropAt(layout, section, 1, kBarWidth * bars, kCopying).has_value());
    }
}

TEST_CASE("a rest dragged to the middle of a chord replaces it", "[chord-row-layout]")
{
    const auto section = restBetweenChords();

    CHECK(slotDropAt(layoutOf(section), section, 1, kBarWidth * 0.5f, kMoving) ==
          RowDrop{.kind = DropKind::Replace, .index = 0});
}

TEST_CASE("a rest moved to a later edge counts it as taken out", "[chord-row-layout]")
{
    const auto section = restBetweenChords();

    CHECK(slotDropAt(layoutOf(section), section, 1, kBarWidth * 3, kMoving) ==
          RowDrop{.kind = DropKind::Insert, .index = 2});
}

TEST_CASE("an ending's only chord moved to a later edge leaves its slot behind", "[chord-row-layout]")
{
    const auto section =
        withRepeat(fourChords(),
                   {.startSlot = 0, .bodySlotCount = 1, .passCount = 2, .endings = {ending(1, {1}), ending(1, {2})}});

    CHECK(slotDropAt(layoutOf(section), section, 1, kBarWidth * 4, kMoving) ==
          RowDrop{.kind = DropKind::Insert, .index = 4});
}

TEST_CASE("a chord just before a repeat dropped at its own start has no drop", "[chord-row-layout]")
{
    const auto atBarTwo = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto atBarThree = withRepeat(fourChords(), {.startSlot = 2, .bodySlotCount = 2});
    const auto layout = layoutOf(atBarTwo);

    CHECK_FALSE(slotDropAt(layout, atBarTwo, 0, layout.blocks[0].left + kReach, kMoving).has_value());
    CHECK_FALSE(slotDropAt(layout, atBarTwo, 0, -kReach, kMoving).has_value());
    CHECK_FALSE(slotDropAt(layoutOf(atBarThree), atBarThree, 1, kBarWidth + kReach, kMoving).has_value());
}

TEST_CASE("lifted chords sit side by side around the grabbed one", "[chord-row-layout]")
{
    const Section section{
        .slots = {slot("C", kCommonTimeBar), slot("G", kCommonTimeBar * 2), slot("Am", kCommonTimeBar)}};
    const auto layout = layoutOf(section);
    const std::vector<std::size_t> dragged{0, 2};

    const auto lifted = liftedSpans(layout, dragged, 2);

    REQUIRE(lifted.size() == dragged.size());
    CHECK_THAT(lifted[1].left, WithinAbs(layout.blocks[2].left, kTolerance));
    CHECK_THAT(lifted[1].width, WithinAbs(layout.blocks[2].width, kTolerance));
    CHECK_THAT(lifted[0].right(), WithinAbs(layout.blocks[2].left, kTolerance));
    CHECK_THAT(lifted[0].width, WithinAbs(layout.blocks[0].width, kTolerance));
}

TEST_CASE("lifted chords on both sides of the grabbed one keep their widths", "[chord-row-layout]")
{
    const Section section{
        .slots = {slot("C", kCommonTimeBar), slot("G", kCommonTimeBar * 2), slot("Am", kCommonTimeBar)}};
    const auto layout = layoutOf(section);
    const std::vector<std::size_t> dragged{0, 1, 2};

    const auto lifted = liftedSpans(layout, dragged, 1);

    REQUIRE(lifted.size() == dragged.size());
    CHECK_THAT(lifted[1].left, WithinAbs(layout.blocks[1].left, kTolerance));
    CHECK_THAT(lifted[0].right(), WithinAbs(lifted[1].left, kTolerance));
    CHECK_THAT(lifted[2].left, WithinAbs(lifted[1].right(), kTolerance));
    for (std::size_t position = 0; position < dragged.size(); ++position)
    {
        CHECK_THAT(lifted[position].width, WithinAbs(layout.blocks[dragged[position]].width, kTolerance));
    }
}

namespace
{

ChordRowLayout middleBarsRepeated()
{
    return layoutOf(withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2}));
}

} // namespace

TEST_CASE("each repeat sign takes its own space between bars", "[chord-row-layout]")
{
    const auto layout = middleBarsRepeated();

    REQUIRE(layout.signs.size() == 2);
    CHECK(layout.signs[0].kind == SignKind::RepeatStart);
    CHECK_THAT(layout.signs[0].left, WithinAbs(kBarWidth, kTolerance));
    CHECK(layout.signs[1].kind == SignKind::RepeatEnd);
    CHECK_THAT(layout.signs[1].left, WithinAbs(3 * kBarWidth + kSignWidth, kTolerance));
}

TEST_CASE("chords after a repeat sign move right at full width", "[chord-row-layout]")
{
    const auto layout = middleBarsRepeated();

    checkSpan(layout.blocks[0], 0.0f, kBarWidth);
    checkSpan(layout.blocks[1], kBarWidth + kSignWidth, kBarWidth);
    checkSpan(layout.blocks[3], 3 * kBarWidth + 2 * kSignWidth, kBarWidth);
    CHECK_THAT(layout.sectionEnd, WithinAbs(4 * kBarWidth + 2 * kSignWidth, kTolerance));
}

TEST_CASE("bar lines move right with the repeat signs", "[chord-row-layout]")
{
    const auto bars = barLines(middleBarsRepeated());

    REQUIRE(bars.size() >= 5);
    CHECK_THAT(bars[1].x, WithinAbs(kBarWidth + kSignWidth, kTolerance));
    CHECK_THAT(bars[3].x, WithinAbs(3 * kBarWidth + 2 * kSignWidth, kTolerance));
    CHECK_THAT(bars[4].x, WithinAbs(4 * kBarWidth + 2 * kSignWidth, kTolerance));
}

TEST_CASE("the playhead skips over a repeat sign's area", "[chord-row-layout]")
{
    const auto layout = middleBarsRepeated();

    CHECK_THAT(xAt(layout, kCommonTimeBar), WithinAbs(kBarWidth + kSignWidth, kTolerance));
    CHECK_THAT(xAt(layout, 2 * kCommonTimeBar), WithinAbs(2 * kBarWidth + kSignWidth, kTolerance));
}

TEST_CASE("a repeat sign's area takes no beats", "[chord-row-layout]")
{
    const auto layout = middleBarsRepeated();

    CHECK_THAT(beatsAt(layout, kBarWidth + kSignWidth / 2), WithinAbs(kCommonTimeBar, kTolerance));
    CHECK_THAT(beatsAt(layout, xAt(layout, 3.5 * kCommonTimeBar)), WithinAbs(3.5 * kCommonTimeBar, kTolerance));
}

TEST_CASE("a repeat sign stands in for the bar line after its area", "[chord-row-layout]")
{
    const auto layout = middleBarsRepeated();

    CHECK(signReplacesLineAt(layout, kBarWidth + kSignWidth));
    CHECK(signReplacesLineAt(layout, layout.sectionEnd - kBarWidth));
    CHECK_FALSE(signReplacesLineAt(layout, 2 * kBarWidth + kSignWidth));
}

TEST_CASE("a chord right after a repeat sign has no start edge", "[chord-row-layout]")
{
    const auto layout = middleBarsRepeated();
    const float justInside = layout.blocks[1].left + 1.0f;

    CHECK(hitAt(layout, justInside, RowBand::Chords, 1, {.addButton = kReach, .edge = kReach}) ==
          RowTarget{.hit = RowHit::Block, .index = 1});
}

TEST_CASE("a drop on a start sign's area goes before the repeat", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = layoutOf(section);
    const float signLeft = layout.signs.front().left;
    const RowDrop before{.kind = DropKind::Insert, .index = 1, .segmentSource = SegmentSource::PreviousSlot};

    CHECK(dropTargetAt(layout, section, signLeft + kSignWidth * 0.25f) == before);
    CHECK(dropTargetAt(layout, section, signLeft + kSignWidth * 0.75f) == before);
}

TEST_CASE("a drop on an end sign's area goes after the repeat", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = layoutOf(section);
    const float signLeft = layout.signs.back().left;
    const RowDrop after{.kind = DropKind::Insert, .index = 3, .segmentSource = SegmentSource::NextSlot};

    CHECK(dropTargetAt(layout, section, signLeft + kSignWidth * 0.25f) == after);
    CHECK(dropTargetAt(layout, section, signLeft + kSignWidth * 0.75f) == after);
}

TEST_CASE("a drop on the edge of a repeat's first chord goes inside", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = layoutOf(section);

    CHECK(dropTargetAt(layout, section, layout.blocks[1].left + kReach) ==
          RowDrop{.kind = DropKind::Insert, .index = 1, .segmentSource = SegmentSource::NextSlot});
    CHECK(dropTargetAt(layout, section, layout.blocks[0].right() - kReach) ==
          RowDrop{.kind = DropKind::Insert, .index = 1, .segmentSource = SegmentSource::PreviousSlot});
}

TEST_CASE("a drop on the edge of a repeat's last chord goes inside", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = layoutOf(section);

    CHECK(dropTargetAt(layout, section, layout.blocks[2].right() - kReach) ==
          RowDrop{.kind = DropKind::Insert, .index = 3, .segmentSource = SegmentSource::PreviousSlot});
    CHECK(dropTargetAt(layout, section, layout.blocks[3].left + kReach) ==
          RowDrop{.kind = DropKind::Insert, .index = 3, .segmentSource = SegmentSource::NextSlot});
}

TEST_CASE("a drop at bar 1 goes before or inside a repeat that starts there", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 0, .bodySlotCount = 2});
    const auto layout = layoutOf(section);

    CHECK(insertDropAt(layout, kSignWidth * 0.75f) ==
          RowDrop{.kind = DropKind::Insert, .index = 0, .segmentSource = SegmentSource::PreviousSlot});
    CHECK(insertDropAt(layout, layout.blocks[0].left + kReach) == RowDrop{.kind = DropKind::Insert, .index = 0});
}

TEST_CASE("a drop at the section's end goes inside or after a repeat there", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 2, .bodySlotCount = 2});
    const auto layout = layoutOf(section);
    const auto end = section.slots.size();

    CHECK(insertDropAt(layout, layout.sectionEnd - kSignWidth * 0.75f) ==
          RowDrop{.kind = DropKind::Insert, .index = end});
    CHECK(insertDropAt(layout, layout.blocks.back().right() - kReach) ==
          RowDrop{.kind = DropKind::Insert, .index = end, .segmentSource = SegmentSource::PreviousSlot});
}

TEST_CASE("the insert marker stands on the side of the sign a drop goes on", "[chord-row-layout]")
{
    const auto layout = middleBarsRepeated();
    const auto& sign = layout.signs.front();

    CHECK_THAT(insertX(layout, {.kind = DropKind::Insert, .index = 1, .segmentSource = SegmentSource::PreviousSlot}),
               WithinAbs(sign.left, kTolerance));
    CHECK_THAT(insertX(layout, {.kind = DropKind::Insert, .index = 1}), WithinAbs(sign.left + kSignWidth, kTolerance));
}

TEST_CASE("the insert marker for a sign area drop stands outside the sign", "[chord-row-layout]")
{
    const auto layout = middleBarsRepeated();
    const auto& start = layout.signs.front();
    const auto& end = layout.signs.back();

    CHECK_THAT(insertX(layout, insertDropAt(layout, start.left + kSignWidth / 2)), WithinAbs(start.left, kTolerance));
    CHECK_THAT(insertX(layout, insertDropAt(layout, end.left + kSignWidth / 2)),
               WithinAbs(end.left + kSignWidth, kTolerance));
}

TEST_CASE("the last chord in a repeat moves just outside it from the sign", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = layoutOf(section);
    const float signLeft = layout.signs.back().left;

    CHECK(slotDropAt(layout, section, 2, signLeft + kSignWidth / 2, kMoving) ==
          RowDrop{.kind = DropKind::Insert, .index = 2, .segmentSource = SegmentSource::NextSlot});
    CHECK_FALSE(slotDropAt(layout, section, 2, layout.blocks[2].right() - kReach, kMoving).has_value());
}

TEST_CASE("the first chord in a repeat moves just before it from the sign", "[chord-row-layout]")
{
    const auto section = withRepeat(fourChords(), {.startSlot = 1, .bodySlotCount = 2});
    const auto layout = layoutOf(section);
    const float signLeft = layout.signs.front().left;

    CHECK(slotDropAt(layout, section, 1, signLeft + kSignWidth / 2, kMoving) ==
          RowDrop{.kind = DropKind::Insert, .index = 1, .segmentSource = SegmentSource::PreviousSlot});
    CHECK_FALSE(slotDropAt(layout, section, 1, layout.blocks[1].left + kReach, kMoving).has_value());
}
