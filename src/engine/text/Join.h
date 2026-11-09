// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <ranges>
#include <string>
#include <string_view>
#include <utility>

namespace guitarcomposer::text
{

template <std::ranges::input_range Parts> std::string joined(Parts&& parts, const std::string_view separator)
{
    return std::forward<Parts>(parts) | std::views::join_with(separator) | std::ranges::to<std::string>();
}

} // namespace guitarcomposer::text
