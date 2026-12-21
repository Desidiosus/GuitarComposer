// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ChipRowLayout.h"

#include <algorithm>

namespace guitarcomposer::plugin
{

std::vector<ChipSpan> layoutChipRow(const std::size_t count, const std::size_t columns, const std::int32_t rowWidth,
                                    const std::int32_t gap)
{
    const auto parts = static_cast<std::int32_t>(std::max(count, columns));
    if (parts == 0)
    {
        return {};
    }
    const auto width = std::max(0, (rowWidth - (parts - 1) * gap) / parts);
    std::vector<ChipSpan> spans;
    spans.reserve(count);
    for (std::size_t index = 0; index < count; ++index)
    {
        spans.push_back({.left = static_cast<std::int32_t>(index) * (width + gap), .width = width});
    }
    return spans;
}

} // namespace guitarcomposer::plugin
