// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/SketchLayout.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::plugin;

namespace
{

constexpr SketchHeights kHeightsAt100{
    .scaleBar = 50, .section = 190, .spaceAboveTabs = 8, .neck = 201, .chordIdeas = 64};
constexpr SketchHeights kHeightsAt150{
    .scaleBar = 75, .section = 278, .spaceAboveTabs = 12, .neck = 291, .chordIdeas = 96};
constexpr SketchBand kSmallestContent{.top = 50, .height = 720};
constexpr SketchBand kTallContent{.top = 50, .height = 1370};

} // namespace

TEST_CASE("Work area then scale bar then section then neck from the top")
{
    const auto layout = layOutSketch(kSmallestContent, kHeightsAt100);

    CHECK(layout.work.top == kSmallestContent.top);
    CHECK(layout.work.bottom() < layout.scaleBar.top);
    CHECK(layout.scaleBar.bottom() < layout.section.top);
    CHECK(layout.section.bottom() < layout.neck.top);
}

TEST_CASE("Neck sits at the bottom of the view in every size")
{
    for (const auto content : {kSmallestContent, kTallContent})
    {
        for (const auto& heights : {kHeightsAt100, kHeightsAt150})
        {
            const auto layout = layOutSketch(content, heights);

            CHECK(layout.neck.bottom() == content.bottom());
            CHECK(layout.neck.height == heights.neck);
        }
    }
}

TEST_CASE("A taller window gives the extra height to the work area")
{
    const auto small = layOutSketch(kSmallestContent, kHeightsAt100);
    const auto tall = layOutSketch(kTallContent, kHeightsAt100);

    CHECK(tall.work.height - small.work.height == kTallContent.height - kSmallestContent.height);
    CHECK(tall.section.height == small.section.height);
    CHECK(tall.scaleBar.height == small.scaleBar.height);
}

TEST_CASE("Parts keep their gaps")
{
    const auto layout = layOutSketch(kSmallestContent, kHeightsAt100);

    CHECK(layout.scaleBar.top - layout.work.bottom() == Metrics::kGap);
    CHECK(layout.neck.top - layout.section.bottom() == Metrics::kSectionGap);
    CHECK(layout.section.top + kHeightsAt100.spaceAboveTabs - layout.scaleBar.bottom() == Metrics::kSectionGap);
}

TEST_CASE("Chord ideas cover the scale bar and end with it")
{
    const auto layout = layOutSketch(kSmallestContent, kHeightsAt100);

    CHECK(layout.chordIdeas.bottom() == layout.scaleBar.bottom());
    CHECK(layout.chordIdeas.height == kHeightsAt100.chordIdeas);
}

TEST_CASE("Chord ideas taller than the room above them start at the top")
{
    auto heights = kHeightsAt100;
    heights.chordIdeas = kSmallestContent.height;

    const auto layout = layOutSketch(kSmallestContent, heights);

    CHECK(layout.chordIdeas.top == kSmallestContent.top);
    CHECK(layout.chordIdeas.bottom() == layout.scaleBar.bottom());
}

TEST_CASE("Work area has no height when the fixed parts fill the view")
{
    constexpr SketchBand kTooShortContent{.top = 50, .height = 300};

    const auto layout = layOutSketch(kTooShortContent, kHeightsAt100);

    CHECK(layout.work.height == 0);
}
