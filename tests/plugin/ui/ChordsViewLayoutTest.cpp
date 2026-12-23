// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/ChordsViewLayout.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::plugin;

namespace
{

constexpr ChordsViewHeights kHeightsAt100{
    .scaleBar = 50, .section = 190, .spaceAboveTabs = 8, .neck = 201, .chordIdeas = 64};
constexpr ChordsViewHeights kHeightsAt150{
    .scaleBar = 75, .section = 278, .spaceAboveTabs = 12, .neck = 291, .chordIdeas = 96};
constexpr VerticalSpan kSmallestContent{.top = 50, .height = 720};
constexpr VerticalSpan kTallContent{.top = 50, .height = 1370};

} // namespace

TEST_CASE("Scales panel then scale bar then section then neck from the top")
{
    const auto layout = layOutChordsView(kSmallestContent, kHeightsAt100);

    CHECK(layout.scalesPanel.top == kSmallestContent.top);
    CHECK(layout.scalesPanel.bottom() < layout.scaleBar.top);
    CHECK(layout.scaleBar.bottom() < layout.section.top);
    CHECK(layout.section.bottom() < layout.neck.top);
}

TEST_CASE("Neck sits at the bottom of the view in every size")
{
    for (const auto content : {kSmallestContent, kTallContent})
    {
        for (const auto& heights : {kHeightsAt100, kHeightsAt150})
        {
            const auto layout = layOutChordsView(content, heights);

            CHECK(layout.neck.bottom() == content.bottom());
            CHECK(layout.neck.height == heights.neck);
        }
    }
}

TEST_CASE("A taller window gives the extra height to the scales panel")
{
    const auto small = layOutChordsView(kSmallestContent, kHeightsAt100);
    const auto tall = layOutChordsView(kTallContent, kHeightsAt100);

    CHECK(tall.scalesPanel.height - small.scalesPanel.height == kTallContent.height - kSmallestContent.height);
    CHECK(tall.section.height == small.section.height);
    CHECK(tall.scaleBar.height == small.scaleBar.height);
}

TEST_CASE("each area from the scales panel down to the neck keeps its gap")
{
    const auto layout = layOutChordsView(kSmallestContent, kHeightsAt100);

    CHECK(layout.scaleBar.top - layout.scalesPanel.bottom() == Metrics::kGap);
    CHECK(layout.neck.top - layout.section.bottom() == Metrics::kSectionGap);
    CHECK(layout.section.top + kHeightsAt100.spaceAboveTabs - layout.scaleBar.bottom() == Metrics::kSectionGap);
}

TEST_CASE("Chord ideas cover the scale bar and end with it")
{
    const auto layout = layOutChordsView(kSmallestContent, kHeightsAt100);

    CHECK(layout.chordIdeas.bottom() == layout.scaleBar.bottom());
    CHECK(layout.chordIdeas.height == kHeightsAt100.chordIdeas);
}

TEST_CASE("Chord ideas taller than the space above them start at the top")
{
    auto heights = kHeightsAt100;
    heights.chordIdeas = kSmallestContent.height;

    const auto layout = layOutChordsView(kSmallestContent, heights);

    CHECK(layout.chordIdeas.top == kSmallestContent.top);
    CHECK(layout.chordIdeas.bottom() == layout.scaleBar.bottom());
}

TEST_CASE("Scales panel has no height when the fixed parts fill the view")
{
    constexpr VerticalSpan kTooShortContent{.top = 50, .height = 300};

    const auto layout = layOutChordsView(kTooShortContent, kHeightsAt100);

    CHECK(layout.scalesPanel.height == 0);
}
