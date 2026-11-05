// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Errors.h"

#include <algorithm>
#include <cstddef>
#include <expected>
#include <string_view>
#include <utility>
#include <vector>

namespace guitarcomposer::theory
{

template <typename Value, typename Read>
std::expected<std::vector<Value>, ParseError> readTokens(const std::string_view text, const std::string_view separators,
                                                         const Read& read)
{
    std::vector<Value> values;
    std::size_t position = 0;
    while (position < text.size())
    {
        if (separators.find(text[position]) != std::string_view::npos)
        {
            ++position;
            continue;
        }
        const auto end = std::min(text.find_first_of(separators, position), text.size());
        std::expected<Value, ParseError> value = read(text.substr(position, end - position), position);
        if (!value)
        {
            return std::unexpected(std::move(value.error()));
        }
        values.push_back(*std::move(value));
        position = end;
    }
    return values;
}

template <typename Value, typename Parse>
std::expected<std::vector<Value>, ParseError> parseTokens(const std::string_view text,
                                                          const std::string_view separators, const Parse& parse)
{
    return readTokens<Value>(
        text, separators,
        [&](const std::string_view token, const std::size_t position) -> std::expected<Value, ParseError>
        {
            auto value = parse(token);
            if (!value)
            {
                value.error().position += position;
            }
            return value;
        });
}

} // namespace guitarcomposer::theory
