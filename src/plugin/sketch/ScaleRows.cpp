// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ScaleRows.h"

#include "plugin/sketch/ScaleText.h"

#include <cstdint>
#include <ranges>
#include <string>
#include <unordered_map>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

std::int32_t sizeOf(const theory::PitchClassSet notes)
{
    return notes.size();
}

ScaleRow rowOf(const theory::ScaleMatch& match, std::string mode)
{
    return {.scale = match.scale,
            .name = theory::formatKey(match.scale, theory::Accidentals::Unicode),
            .notesFit = fitCount(sizeOf(match.matchedNotes), sizeOf(match.matchedNotes | match.otherNotes)),
            .chordsFit = fitCount(match.fittingChords, match.evaluatedChords),
            .mode = std::move(mode),
            .brightness = match.scale.type().brightness};
}

} // namespace

std::vector<ScaleRow> scaleRows(const theory::ScaleMaterial& material, const theory::ScaleFilters& filters,
                                const theory::Catalogue& catalogue)
{
    // theory::findScales() lists each scale type once per root.
    std::unordered_map<std::string, std::string> modeLabels;
    const auto modeOf = [&](const theory::ScaleType& type)
    {
        const auto [found, added] = modeLabels.try_emplace(type.id);
        if (added)
        {
            found->second = modeLabel(type, catalogue);
        }
        return found->second;
    };
    return theory::findScales({.material = material, .filters = filters}, catalogue) |
           std::views::transform([&](const theory::ScaleMatch& match)
                                 { return rowOf(match, modeOf(match.scale.type())); }) |
           std::ranges::to<std::vector>();
}

} // namespace guitarcomposer::plugin
