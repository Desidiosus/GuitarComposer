// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ChordBlockFit.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <optional>

using namespace guitarcomposer::plugin;
using Catch::Matchers::WithinAbs;

namespace
{

constexpr float kBeatWidth = 36.0f;
constexpr float kBarBlock = 140.0f;
constexpr float kThreeFourBarBlock = 104.0f;
constexpr float kHalfBarBlock = 68.0f;
constexpr float kDottedBeatBlock = 50.0f;
constexpr float kBeatBlock = 32.0f;
constexpr float kDottedEighthBlock = 23.0f;
constexpr float kEighthBlock = 14.0f;
constexpr float kSixteenthBlock = 5.0f;

constexpr BlockPaddings kPaddings{.bar = 8.0f, .halfBar = 6.0f, .beat = 4.0f};
constexpr float kRotatedLength = 56.0f;
constexpr float kNarrowWidth = 24.0f;
constexpr float kNameMinWidth = 11.0f;
constexpr float kMaxRadius = 6.0f;
constexpr float kEighthRadius = 3.5f;
constexpr float kSixteenthRadius = 1.25f;
constexpr float kTolerance = 0.001f;

constexpr float kShortNumeral = 10.0f;
constexpr BlockTextWidths kShortName{.name = {20.0f, 17.0f, 14.0f}, .numeral = kShortNumeral};
constexpr BlockTextWidths kBeatTooNarrowName{.name = {30.0f, 26.0f, 22.0f}, .numeral = kShortNumeral};
constexpr BlockTextWidths kHalfBarTooNarrowName{.name = {60.0f, 52.0f, 44.0f}, .numeral = kShortNumeral};
constexpr BlockTextWidths kTooLongName{.name = {90.0f, 80.0f, 70.0f}, .numeral = kShortNumeral};

BlockSizes sizesOf(const float blockWidth)
{
    return {.blockWidth = blockWidth,
            .sidePadding = blockSidePadding(blockWidth, kBeatWidth, kPaddings),
            .rotatedLength = kRotatedLength,
            .narrowWidth = kNarrowWidth,
            .nameMinWidth = kNameMinWidth};
}

std::optional<NameFit> fitOn(const float blockWidth, const BlockTextWidths& widths)
{
    return fitName(sizesOf(blockWidth), widths);
}

} // namespace

TEST_CASE("Beat and dotted beat blocks have the beat padding", "[chord-block-fit]")
{
    CHECK_THAT(blockSidePadding(kBeatBlock, kBeatWidth, kPaddings), WithinAbs(kPaddings.beat, kTolerance));
    CHECK_THAT(blockSidePadding(kDottedBeatBlock, kBeatWidth, kPaddings), WithinAbs(kPaddings.beat, kTolerance));
    CHECK_THAT(blockSidePadding(kEighthBlock, kBeatWidth, kPaddings), WithinAbs(kPaddings.beat, kTolerance));
}

TEST_CASE("A half-bar block has the half-bar padding", "[chord-block-fit]")
{
    CHECK_THAT(blockSidePadding(kHalfBarBlock, kBeatWidth, kPaddings), WithinAbs(kPaddings.halfBar, kTolerance));
}

TEST_CASE("A bar in 4/4 or 3/4 has the bar padding", "[chord-block-fit]")
{
    CHECK_THAT(blockSidePadding(kBarBlock, kBeatWidth, kPaddings), WithinAbs(kPaddings.bar, kTolerance));
    CHECK_THAT(blockSidePadding(kThreeFourBarBlock, kBeatWidth, kPaddings), WithinAbs(kPaddings.bar, kTolerance));
}

TEST_CASE("A name that fits upright is large with its numeral", "[chord-block-fit]")
{
    CHECK(fitOn(kBeatBlock, kShortName) == NameFit{.size = NameSize::Large, .numeral = true});
}

TEST_CASE("A name too wide for a beat is rotated at the large size", "[chord-block-fit]")
{
    CHECK(fitOn(kBeatBlock, kBeatTooNarrowName) == NameFit{.size = NameSize::Large, .rotated = true});
}

TEST_CASE("A half-bar name shrinks upright before it is rotated", "[chord-block-fit]")
{
    CHECK(fitOn(kHalfBarBlock, kHalfBarTooNarrowName) == NameFit{.size = NameSize::Medium, .numeral = true});
}

TEST_CASE("A rotated name on a block narrower than 24 px is small", "[chord-block-fit]")
{
    CHECK(fitOn(kEighthBlock, kBeatTooNarrowName) == NameFit{.size = NameSize::Small, .rotated = true});
    CHECK(fitOn(kDottedEighthBlock, kBeatTooNarrowName) == NameFit{.size = NameSize::Small, .rotated = true});
}

TEST_CASE("A name that fits in no way is truncated along the longer side", "[chord-block-fit]")
{
    CHECK(fitOn(kBeatBlock, kTooLongName) == NameFit{.size = NameSize::Small, .rotated = true, .truncated = true});
    CHECK(fitOn(kHalfBarBlock, kTooLongName) == NameFit{.size = NameSize::Small, .truncated = true, .numeral = true});
}

TEST_CASE("A sixteenth has no name", "[chord-block-fit]")
{
    CHECK_FALSE(fitOn(kSixteenthBlock, kShortName).has_value());
}

TEST_CASE("The numeral shows only when all of it fits", "[chord-block-fit]")
{
    constexpr float kUprightLength = kHalfBarBlock - 2 * kPaddings.halfBar;
    auto widths = kShortName;
    widths.numeral = kUprightLength;
    CHECK(fitOn(kHalfBarBlock, widths)->numeral);
    widths.numeral = kUprightLength + 1.0f;
    CHECK_FALSE(fitOn(kHalfBarBlock, widths)->numeral);
}

TEST_CASE("A rotated name has no numeral", "[chord-block-fit]")
{
    CHECK_FALSE(fitOn(kBeatBlock, kBeatTooNarrowName)->numeral);
}

TEST_CASE("A block without a numeral shows none", "[chord-block-fit]")
{
    auto widths = kShortName;
    widths.numeral = 0.0f;
    CHECK_FALSE(fitOn(kBarBlock, widths)->numeral);
}

TEST_CASE("Corners are at most a quarter of the block width", "[chord-block-fit]")
{
    CHECK_THAT(blockCornerRadius(kBeatBlock, kMaxRadius), WithinAbs(kMaxRadius, kTolerance));
    CHECK_THAT(blockCornerRadius(kEighthBlock, kMaxRadius), WithinAbs(kEighthRadius, kTolerance));
    CHECK_THAT(blockCornerRadius(kSixteenthBlock, kMaxRadius), WithinAbs(kSixteenthRadius, kTolerance));
}

TEST_CASE("The ring is outside a block narrower than 24 px", "[chord-block-fit]")
{
    CHECK(hasRingOutside(kDottedEighthBlock, kNarrowWidth));
    CHECK(hasRingOutside(kSixteenthBlock, kNarrowWidth));
    CHECK_FALSE(hasRingOutside(kNarrowWidth, kNarrowWidth));
    CHECK_FALSE(hasRingOutside(kBeatBlock, kNarrowWidth));
}
