// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <charconv>
#include <cmath>
#include <concepts>
#include <optional>
#include <string_view>
#include <system_error>

namespace guitarcomposer::text
{

template <typename Number>
    requires(std::integral<Number> && !std::same_as<Number, bool>) || std::floating_point<Number>
std::optional<Number> parseNumber(const std::string_view text)
{
    Number number{};
    const auto* const end = text.data() + text.size();
    if (const auto [stop, error] = std::from_chars(text.data(), end, number); error != std::errc{} || stop != end)
    {
        return std::nullopt;
    }
    if constexpr (std::floating_point<Number>)
    {
        if (!std::isfinite(number))
        {
            return std::nullopt;
        }
    }
    return number;
}

} // namespace guitarcomposer::text
