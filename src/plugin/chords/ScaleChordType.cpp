// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ScaleChordType.h"

#include <algorithm>
#include <cstddef>
#include <iterator>

namespace guitarcomposer::plugin
{

namespace
{

struct ChordTypeInfo
{
    std::string_view name;
    ChordTypeGroup group;
};

ChordTypeInfo infoOf(const ScaleChordType chordType)
{
    switch (chordType)
    {
    case ScaleChordType::Triads:
        return {.name = "Triads", .group = ChordTypeGroup::Extensions};
    case ScaleChordType::Sevenths:
        return {.name = "7ths", .group = ChordTypeGroup::Extensions};
    case ScaleChordType::Ninths:
        return {.name = "9ths", .group = ChordTypeGroup::Extensions};
    case ScaleChordType::Elevenths:
        return {.name = "11ths", .group = ChordTypeGroup::Extensions};
    case ScaleChordType::Thirteenths:
        return {.name = "13ths", .group = ChordTypeGroup::Extensions};
    case ScaleChordType::Sus2:
        return {.name = "Sus2", .group = ChordTypeGroup::Extensions};
    case ScaleChordType::Sus4:
        return {.name = "Sus4", .group = ChordTypeGroup::Extensions};
    case ScaleChordType::FirstInversion:
        return {.name = "1st inversion", .group = ChordTypeGroup::Inversions};
    case ScaleChordType::SecondInversion:
        return {.name = "2nd inversion", .group = ChordTypeGroup::Inversions};
    }
    return infoOf(ScaleChordType::Triads);
}

} // namespace

std::string_view chordTypeName(const ScaleChordType chordType)
{
    return infoOf(chordType).name;
}

std::string_view groupName(const ChordTypeGroup group)
{
    switch (group)
    {
    case ChordTypeGroup::Extensions:
        return "Extensions";
    case ChordTypeGroup::Inversions:
        return "Inversions";
    }
    return {};
}

ChordTypeGroup groupOf(const ScaleChordType chordType)
{
    return infoOf(chordType).group;
}

ScaleChordType steppedChordType(const ScaleChordType chordType, const std::int32_t step)
{
    constexpr auto kChordTypeCount = static_cast<std::int32_t>(kScaleChordTypes.size());
    const auto index = static_cast<std::int32_t>(
        std::distance(kScaleChordTypes.begin(), std::ranges::find(kScaleChordTypes, chordType)));
    const auto stepped = ((index + step) % kChordTypeCount + kChordTypeCount) % kChordTypeCount;
    return kScaleChordTypes[static_cast<std::size_t>(stepped)];
}

} // namespace guitarcomposer::plugin
