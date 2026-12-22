// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChipRowLayout.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <vector>

using namespace guitarcomposer::plugin;

namespace
{

constexpr std::int32_t kMinimumWindowRow = 880;
constexpr std::int32_t kChipGap = 4;
constexpr std::int32_t kSeventhOfMinimumRow = 122;
constexpr std::int32_t kEighthOfMinimumRow = 106;
constexpr std::size_t kSevenChips = 7;
constexpr std::size_t kEightChips = 8;

std::vector<ChipSpan> scaleBarRow(const std::size_t count)
{
    return layoutChipRow(count, kScaleBarChipColumns, kMinimumWindowRow, kChipGap);
}

std::vector<std::int32_t> widthsOf(const std::vector<ChipSpan>& spans)
{
    return spans | std::views::transform(&ChipSpan::width) | std::ranges::to<std::vector>();
}

std::int32_t rowEnd(const std::vector<ChipSpan>& spans)
{
    return spans.back().left + spans.back().width;
}

} // namespace

TEST_CASE("seven chips each take a seventh of the row", "[chip-row-layout]")
{
    const auto spans = scaleBarRow(kSevenChips);

    CHECK(widthsOf(spans) == std::vector<std::int32_t>(kSevenChips, kSeventhOfMinimumRow));
    CHECK(spans[1].left == kSeventhOfMinimumRow + kChipGap);
    CHECK(rowEnd(spans) <= kMinimumWindowRow);
}

TEST_CASE("fewer chips keep the size of seven", "[chip-row-layout]")
{
    const auto seven = scaleBarRow(kSevenChips);

    for (const std::size_t count : {1U, 3U, 5U, 6U})
    {
        CHECK(scaleBarRow(count) == std::vector(seven.begin(), seven.begin() + static_cast<std::ptrdiff_t>(count)));
    }
}

TEST_CASE("eight chips share the space of seven", "[chip-row-layout]")
{
    const auto spans = scaleBarRow(kEightChips);

    CHECK(widthsOf(spans) == std::vector<std::int32_t>(kEightChips, kEighthOfMinimumRow));
    CHECK(rowEnd(spans) <= kMinimumWindowRow);
}
