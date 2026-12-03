// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <numeric>
#include <vector>

namespace guitarcomposer::plugin
{

/// Shares the room \p width leaves beyond \p contentWidths equally, so the segments fill \p width.
inline std::vector<std::int32_t> segmentWidths(const std::vector<std::int32_t>& contentWidths, const std::int32_t width)
{
    if (contentWidths.empty())
    {
        return {};
    }
    const auto count = static_cast<std::int32_t>(contentWidths.size());
    const std::int32_t spare = width - std::reduce(contentWidths.begin(), contentWidths.end());
    std::int32_t share = spare / count;
    std::int32_t leftOver = spare % count;
    if (leftOver < 0)
    {
        --share;
        leftOver += count;
    }
    std::vector<std::int32_t> widths;
    widths.reserve(contentWidths.size());
    for (std::int32_t index = 0; index < count; ++index)
    {
        widths.push_back(contentWidths[static_cast<std::size_t>(index)] + share + (index < leftOver ? 1 : 0));
    }
    return widths;
}

} // namespace guitarcomposer::plugin
