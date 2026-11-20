// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ScaleColour.h"

#include <algorithm>
#include <cstddef>
#include <iterator>

namespace guitarcomposer::plugin
{

namespace
{

struct ColourInfo
{
    std::string_view name;
    ColourFamily family;
};

ColourInfo infoOf(const ScaleColour colour)
{
    switch (colour)
    {
    case ScaleColour::Triads:
        return {.name = "Triads", .family = ColourFamily::Extensions};
    case ScaleColour::Sevenths:
        return {.name = "7ths", .family = ColourFamily::Extensions};
    case ScaleColour::Ninths:
        return {.name = "9ths", .family = ColourFamily::Extensions};
    case ScaleColour::Elevenths:
        return {.name = "11ths", .family = ColourFamily::Extensions};
    case ScaleColour::Thirteenths:
        return {.name = "13ths", .family = ColourFamily::Extensions};
    case ScaleColour::Sus2:
        return {.name = "Sus2", .family = ColourFamily::Extensions};
    case ScaleColour::Sus4:
        return {.name = "Sus4", .family = ColourFamily::Extensions};
    case ScaleColour::FirstInversion:
        return {.name = "1st inversion", .family = ColourFamily::Inversions};
    case ScaleColour::SecondInversion:
        return {.name = "2nd inversion", .family = ColourFamily::Inversions};
    }
    return infoOf(ScaleColour::Triads);
}

} // namespace

std::string_view colourName(const ScaleColour colour)
{
    return infoOf(colour).name;
}

std::string_view familyName(const ColourFamily family)
{
    switch (family)
    {
    case ColourFamily::Extensions:
        return "Extensions";
    case ColourFamily::Inversions:
        return "Inversions";
    }
    return {};
}

ColourFamily familyOf(const ScaleColour colour)
{
    return infoOf(colour).family;
}

ScaleColour steppedColour(const ScaleColour colour, const std::int32_t step)
{
    constexpr auto kColourCount = static_cast<std::int32_t>(kScaleColours.size());
    const auto index =
        static_cast<std::int32_t>(std::distance(kScaleColours.begin(), std::ranges::find(kScaleColours, colour)));
    const auto stepped = ((index + step) % kColourCount + kColourCount) % kColourCount;
    return kScaleColours[static_cast<std::size_t>(stepped)];
}

} // namespace guitarcomposer::plugin
