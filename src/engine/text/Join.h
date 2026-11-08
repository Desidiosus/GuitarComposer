// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <ranges>
#include <span>
#include <string>
#include <string_view>

namespace guitarcomposer::text
{

inline std::string joined(const std::span<const std::string> parts, const std::string_view separator)
{
    return parts | std::views::join_with(separator) | std::ranges::to<std::string>();
}

} // namespace guitarcomposer::text
