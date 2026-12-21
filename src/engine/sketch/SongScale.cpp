// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/SongScale.h"

#include "engine/sketch/SketchChord.h"

namespace guitarcomposer::sketch
{

theory::ScaleInput scaleInputOf(const Sketch& sketch, const std::span<const SectionId> sections,
                                const theory::Catalogue& catalogue)
{
    theory::ScaleInput input;
    for (const auto& sketchChord : chordsIn(sketch, sections))
    {
        // No scale here, or detection would depend on its own result.
        if (const auto chord = displayedName(sketchChord, std::nullopt, catalogue, {}))
        {
            input.chords.push_back(*chord);
            input.notes = input.notes | chord->pitchClasses();
        }
    }
    return input;
}

std::optional<theory::Scale> detectedScale(const theory::ScaleInput& input, const theory::Catalogue& catalogue)
{
    if (input.chords.empty())
    {
        return std::nullopt;
    }
    const auto matches = theory::findScales({.input = input, .filters = {}}, catalogue);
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
    return detectedScale(scaleInputOf(sketch, {}, catalogue), catalogue);
}

} // namespace guitarcomposer::sketch
