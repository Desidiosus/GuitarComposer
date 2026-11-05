// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <juce_data_structures/juce_data_structures.h>
#include <optional>
#include <string_view>
#include <utility>

namespace guitarcomposer::plugin
{

template <typename Enum, std::size_t Size> using Names = std::array<std::pair<Enum, const char*>, Size>;

template <typename Enum, std::size_t Size>
std::optional<Enum> findChoice(const std::string_view text, const Names<Enum, Size>& names)
{
    for (const auto& [candidate, name] : names)
    {
        if (text == name)
        {
            return candidate;
        }
    }
    return std::nullopt;
}

template <typename Enum, std::size_t Size>
std::optional<Enum> findChoice(const juce::var& value, const Names<Enum, Size>& names)
{
    return findChoice(std::string_view(value.toString().toStdString()), names);
}

template <typename Enum, std::size_t Size> const char* nameOf(const Names<Enum, Size>& names, Enum value)
{
    for (const auto& [candidate, name] : names)
    {
        if (candidate == value)
        {
            return name;
        }
    }
    return "";
}

template <typename Enum, std::size_t Size> juce::String choiceName(const Names<Enum, Size>& names, Enum value)
{
    return nameOf(names, value);
}

template <typename Enum, std::size_t Size>
void writeChoice(juce::ValueTree& tree, const juce::Identifier& id, const Names<Enum, Size>& names, Enum value)
{
    tree.setProperty(id, choiceName(names, value), nullptr);
}

inline std::optional<std::int32_t> integerFrom(const juce::var& value)
{
    const auto text = value.toString();
    if (const auto digits = text.startsWithChar('-') ? text.substring(1) : text;
        digits.isEmpty() || digits.length() > 9 || !digits.containsOnly("0123456789"))
    {
        return std::nullopt;
    }
    return text.getIntValue();
}

inline bool isIntegerIn(const juce::var& value, const std::int32_t min, const std::int32_t max)
{
    const auto number = integerFrom(value);
    return number && *number >= min && *number <= max;
}

inline juce::StringArray spaceSeparated(const juce::String& text)
{
    juce::StringArray tokens;
    tokens.addTokens(text, " ", "");
    tokens.removeEmptyStrings();
    return tokens;
}

inline bool isBoolean(const juce::var& value)
{
    const auto text = value.toString();
    return text == "0" || text == "1" || text == "true" || text == "false";
}

} // namespace guitarcomposer::plugin
