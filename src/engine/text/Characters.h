// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cstddef>
#include <string_view>

namespace guitarcomposer::text
{

constexpr bool isDigit(const char c)
{
    return c >= '0' && c <= '9';
}

constexpr bool isContinuationByte(const char c)
{
    return (static_cast<unsigned char>(c) & 0xC0) == 0x80;
}

constexpr std::size_t codePointLength(const char lead)
{
    const auto byte = static_cast<unsigned char>(lead);
    if ((byte & 0xE0) == 0xC0)
    {
        return 2;
    }
    if ((byte & 0xF0) == 0xE0)
    {
        return 3;
    }
    if ((byte & 0xF8) == 0xF0)
    {
        return 4;
    }
    return 1;
}

constexpr std::string_view firstCharacter(const std::string_view text)
{
    if (text.empty())
    {
        return text;
    }
    const auto expectedLength = std::min(codePointLength(text.front()), text.size());
    std::size_t length = 1;
    while (length < expectedLength && isContinuationByte(text[length]))
    {
        ++length;
    }
    return text.substr(0, length);
}

constexpr std::string_view firstCharacters(const std::string_view text, const std::size_t count)
{
    std::size_t end = 0;
    for (std::size_t taken = 0; taken < count && end < text.size(); ++taken)
    {
        end += firstCharacter(text.substr(end)).size();
    }
    return text.substr(0, end);
}

} // namespace guitarcomposer::text
