// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace guitarcomposer::text
{

template <std::ranges::input_range Parts> std::string joined(Parts&& parts, const std::string_view separator)
{
    return std::forward<Parts>(parts) | std::views::join_with(separator) | std::ranges::to<std::string>();
}

/// Reads like "A, B and C".
inline std::string listed(const std::vector<std::string>& items)
{
    std::string text;
    for (std::size_t index = 0; index < items.size(); ++index)
    {
        if (index > 0)
        {
            text += index + 1 == items.size() ? " and " : ", ";
        }
        text += items[index];
    }
    return text;
}

} // namespace guitarcomposer::text
