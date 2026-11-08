// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cctype>
#include <string_view>

namespace guitarcomposer::text
{

inline bool sameIgnoringCase(const char a, const char b)
{
    return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
}

inline bool equalsIgnoringCase(const std::string_view a, const std::string_view b)
{
    return std::ranges::equal(a, b, sameIgnoringCase);
}

inline bool containsIgnoringCase(const std::string_view text, const std::string_view search)
{
    return search.empty() || !std::ranges::search(text, search, sameIgnoringCase).empty();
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
