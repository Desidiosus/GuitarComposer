// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/SongScale.h"

#include "engine/sketch/SketchChord.h"

namespace guitarcomposer::sketch
{

theory::ScaleMaterial materialOf(const Sketch& sketch, const std::span<const SectionId> sections,
                                 const theory::Catalogue& catalogue)
{
    theory::ScaleMaterial material;
    for (const auto& section : sketch.sections)
    {
        if (!isChosen(section, sections))
        {
            continue;
        }
        for (const auto& slot : section.slots)
        {
            if (!slot.chord)
            {
                continue;
            }
            // No scale here, or detection would depend on its own result.
            if (const auto chord = shownChord(*slot.chord, std::nullopt, catalogue, {}))
            {
                material.chords.push_back(*chord);
                material.notes = material.notes | chord->pitchClasses();
            }
        }
    }
    return material;
}

std::optional<theory::Scale> detectedScale(const theory::ScaleMaterial& material, const theory::Catalogue& catalogue)
{
    if (material.chords.empty())
    {
        return std::nullopt;
    }
    const auto matches = theory::findScales({.material = material, .filters = {}}, catalogue);
    if (matches.empty())
    {
        return std::nullopt;
    }
    return matches.front().scale;
}

std::optional<theory::Scale> songScale(const Sketch& sketch, const theory::Catalogue& catalogue)
{
    if (sketch.scale)
    {
        return sketch.scale;
    }
    return detectedScale(materialOf(sketch, {}, catalogue), catalogue);
}

} // namespace guitarcomposer::sketch
