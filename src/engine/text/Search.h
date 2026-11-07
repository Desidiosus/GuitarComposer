// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cctype>
#include <string_view>

namespace guitarcomposer::text
{

inline bool containsIgnoringCase(const std::string_view text, const std::string_view search)
{
    return search.empty() || !std::ranges::search(text, search, [](const unsigned char a, const unsigned char b)
                                                  { return std::tolower(a) == std::tolower(b); })
                                  .empty();
}

inline std::string_view trimmed(const std::string_view text)
{
    constexpr std::string_view kSpaces = " \t";
    const auto first = text.find_first_not_of(kSpaces);
    if (first == std::string_view::npos)
    {
        return {};
    }
    return text.substr(first, text.find_last_not_of(kSpaces) - first + 1);
}

} // namespace guitarcomposer::text
