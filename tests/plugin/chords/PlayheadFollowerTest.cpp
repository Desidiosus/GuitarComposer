// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/PlayheadFollower.h"

#include "ChordRowLayoutHelpers.h"
#include "SessionTestData.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstddef>

using namespace guitarcomposer::plugin;
using namespace testdata;
using Catch::Matchers::WithinAbs;

namespace
{

constexpr std::size_t kBarCount = 16;
constexpr float kViewWidth = 440.0f;
constexpr float kTolerance = 0.001f;

struct FollowedRow
{
    ChordRowLayout layout = layoutOf(oneBarChords(kBarCount));
    PlayheadFollower follower;
    float viewLeft = 0.0f;

    void scrollToBar(const std::size_t bar) { viewLeft = layout.blocks[bar].left; }

    void playBar(const std::size_t bar)
    {
        const float maxViewLeft = layout.width - kViewWidth;
        const double barStart = static_cast<double>(bar) * kCommonTimeBarBeats;
        for (double beat = 0.0; beat < kCommonTimeBarBeats; ++beat)
        {
            const RowSpan view{.left = viewLeft, .width = kViewWidth};
            viewLeft = std::min(maxViewLeft, follower.update(layout, barStart + beat, view));
        }
    }

    void checkFirstBarInView(const std::size_t bar) const
    {
        CHECK_THAT(viewLeft, WithinAbs(layout.blocks[bar].left, kTolerance));
    }
};

} // namespace

TEST_CASE("the view follows from the start of playback", "[playhead-follower]")
{
    FollowedRow row;
    row.scrollToBar(8);
    row.playBar(0);
    row.checkFirstBarInView(0);
    row.playBar(4);
    row.checkFirstBarInView(4);
}

TEST_CASE("the view stays where the user scrolled away from the playhead", "[playhead-follower]")
{
    FollowedRow row;
    row.playBar(4);
    row.scrollToBar(8);
    row.playBar(5);
    row.checkFirstBarInView(8);
    row.playBar(0);
    row.checkFirstBarInView(8);
}

TEST_CASE("the view still follows after a scroll that keeps the playhead in view", "[playhead-follower]")
{
    FollowedRow row;
    row.playBar(4);
    row.scrollToBar(3);
    row.playBar(4);
    row.checkFirstBarInView(3);
    row.playBar(6);
    row.checkFirstBarInView(6);
}

TEST_CASE("the view follows again when the playhead plays into it", "[playhead-follower]")
{
    FollowedRow row;
    row.playBar(4);
    row.scrollToBar(6);
    row.playBar(5);
    row.playBar(6);
    row.checkFirstBarInView(6);
    row.playBar(9);
    row.checkFirstBarInView(9);
}

TEST_CASE("the view follows again when the user scrolls back to the playhead", "[playhead-follower]")
{
    FollowedRow row;
    row.playBar(4);
    row.scrollToBar(8);
    row.playBar(4);
    row.scrollToBar(3);
    row.playBar(4);
    row.playBar(6);
    row.checkFirstBarInView(6);
}

TEST_CASE("the view goes back to the playhead after a pause", "[playhead-follower]")
{
    FollowedRow row;
    row.playBar(4);
    row.follower.pause();
    row.scrollToBar(8);
    row.playBar(5);
    row.checkFirstBarInView(5);
}

TEST_CASE("the view stays after a pause if the user had scrolled away", "[playhead-follower]")
{
    FollowedRow row;
    row.playBar(4);
    row.scrollToBar(8);
    row.playBar(4);
    row.follower.pause();
    row.scrollToBar(9);
    row.playBar(5);
    row.checkFirstBarInView(9);
}

TEST_CASE("the view follows a jump back from the end of the row", "[playhead-follower]")
{
    FollowedRow row;
    row.playBar(kBarCount - 1);
    row.playBar(0);
    row.checkFirstBarInView(0);
}
