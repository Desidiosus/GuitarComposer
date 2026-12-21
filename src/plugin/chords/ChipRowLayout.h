// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace guitarcomposer::plugin
{

inline constexpr std::size_t kScaleBarChipColumns = 7;
inline constexpr std::size_t kMinRecordedChipColumns = 10;
// Full rows end on a multiple of five, which makes chords easy to count.
inline constexpr std::size_t kRecordedChipColumnStep = 5;

struct ChipSpan
{
    std::int32_t left = 0;
    std::int32_t width = 0;

    bool operator==(const ChipSpan&) const = default;
};

std::size_t recordedChipColumns(std::int32_t rowWidth, std::int32_t minChipWidth, std::int32_t gap);

/// Splits \p rowWidth into at least \p columns equal parts, so fewer chips keep their size.
std::vector<ChipSpan> layoutChipRow(std::size_t count, std::size_t columns, std::int32_t rowWidth, std::int32_t gap);

} // namespace guitarcomposer::plugin
