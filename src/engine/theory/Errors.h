// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <expected>
#include <string>
#include <string_view>
#include <utility>

namespace guitarcomposer::theory
{

struct ParseError
{
    std::size_t position = 0;
    std::string token;
    std::string message;

    bool operator==(const ParseError&) const = default;
};

inline std::unexpected<ParseError> parseFailure(const std::size_t position, const std::string_view token,
                                                std::string message)
{
    return std::unexpected(
        ParseError{.position = position, .token = std::string(token), .message = std::move(message)});
}

} // namespace guitarcomposer::theory
