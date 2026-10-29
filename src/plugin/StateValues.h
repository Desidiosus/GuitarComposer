// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstddef>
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

template <typename Enum, std::size_t Size>
Enum readChoice(const juce::ValueTree& tree, const juce::Identifier& id, const Names<Enum, Size>& names,
                Enum fallback)
{
    return findChoice(tree.getProperty(id), names).value_or(fallback);
}

template <typename Enum, std::size_t Size> juce::String choiceName(const Names<Enum, Size>& names, Enum value)
{
    for (const auto& [candidate, name] : names)
    {
        if (candidate == value)
        {
            return name;
        }
    }
    return {};
}

template <typename Enum, std::size_t Size>
void writeChoice(juce::ValueTree& tree, const juce::Identifier& id, const Names<Enum, Size>& names,
                 Enum value)
{
    tree.setProperty(id, choiceName(names, value), nullptr);
}

template <typename Enum, std::size_t Size>
bool isChoice(const juce::var& value, const Names<Enum, Size>& names)
{
    return findChoice(value, names).has_value();
}

inline std::optional<int> integerFrom(const juce::var& value)
{
    const auto text = value.toString();
    if (const auto digits = text.startsWithChar('-') ? text.substring(1) : text;
        digits.isEmpty() || digits.length() > 9 || !digits.containsOnly("0123456789"))
    {
        return std::nullopt;
    }
    return text.getIntValue();
}

inline bool isIntegerIn(const juce::var& value, const int min, const int max)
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

inline void addMissingProperties(juce::ValueTree& tree, const juce::ValueTree& defaults)
{
    for (int index = 0; index < defaults.getNumProperties(); ++index)
    {
        if (const auto id = defaults.getPropertyName(index); !tree.hasProperty(id))
        {
            tree.setProperty(id, defaults.getProperty(id), nullptr);
        }
    }
}

} // namespace guitarcomposer::plugin
