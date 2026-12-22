// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace guitarcomposer::plugin
{

inline constexpr std::size_t kScaleBarChipColumns = 7;

struct ChipSpan
{
    std::int32_t left = 0;
    std::int32_t width = 0;

    bool operator==(const ChipSpan&) const = default;
};

/// Splits \p rowWidth into at least \p columns equal parts, so fewer chips keep their size.
std::vector<ChipSpan> layoutChipRow(std::size_t count, std::size_t columns, std::int32_t rowWidth, std::int32_t gap);

} // namespace guitarcomposer::plugin
