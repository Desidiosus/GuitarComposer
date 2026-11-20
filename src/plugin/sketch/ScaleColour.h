// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace guitarcomposer::plugin
{

enum class ScaleColour : std::uint8_t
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

enum class ColourFamily : std::uint8_t
{
    Extensions,
    Inversions
};

/// Menu order, which is also the order the arrows step through.
inline constexpr std::array kScaleColours{
    ScaleColour::Triads,    ScaleColour::Sevenths,       ScaleColour::Ninths,
    ScaleColour::Elevenths, ScaleColour::Thirteenths,    ScaleColour::Sus2,
    ScaleColour::Sus4,      ScaleColour::FirstInversion, ScaleColour::SecondInversion};

inline constexpr auto kDefaultScaleColour = ScaleColour::Triads;

inline constexpr std::array kColourFamilies{ColourFamily::Extensions, ColourFamily::Inversions};

std::string_view colourName(ScaleColour colour);
std::string_view familyName(ColourFamily family);
ColourFamily familyOf(ScaleColour colour);
/// Loops past either end of plugin::kScaleColours.
ScaleColour steppedColour(ScaleColour colour, std::int32_t step);

} // namespace guitarcomposer::plugin
