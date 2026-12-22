// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace guitarcomposer::plugin
{

enum class ScaleChordType : std::uint8_t
{
    Triads,
    Sevenths,
    Ninths,
    Elevenths,
    Thirteenths,
    Sus2,
    Sus4,
    FirstInversion,
    SecondInversion
};

enum class ChordTypeGroup : std::uint8_t
{
    Extensions,
    Inversions
};

/// Menu order, which is also the order the arrows step through.
inline constexpr std::array kScaleChordTypes{
    ScaleChordType::Triads,    ScaleChordType::Sevenths,       ScaleChordType::Ninths,
    ScaleChordType::Elevenths, ScaleChordType::Thirteenths,    ScaleChordType::Sus2,
    ScaleChordType::Sus4,      ScaleChordType::FirstInversion, ScaleChordType::SecondInversion};

inline constexpr auto kDefaultScaleChordType = ScaleChordType::Triads;

inline constexpr std::array kChordTypeGroups{ChordTypeGroup::Extensions, ChordTypeGroup::Inversions};

std::string_view chordTypeName(ScaleChordType chordType);
std::string_view groupName(ChordTypeGroup group);
ChordTypeGroup groupOf(ScaleChordType chordType);
/// Loops past either end of plugin::kScaleChordTypes.
ScaleChordType steppedChordType(ScaleChordType chordType, std::int32_t step);

} // namespace guitarcomposer::plugin
