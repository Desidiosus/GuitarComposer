// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/SongScale.h"

#include "engine/progression/Chord.h"

namespace guitarcomposer::session
{

theory::ScaleInput scaleInputOf(const Session& session, const std::span<const SectionId> sections,
                                const theory::Catalogue& catalogue)
{
    theory::ScaleInput input;
    for (const auto& progressionChord : chordsIn(session, sections))
    {
        // No scale here, or detection would depend on its own result.
        if (const auto chord = progression::displayedName(progressionChord, std::nullopt, catalogue, {}))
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

std::optional<theory::Scale> songScale(const Session& session, const theory::Catalogue& catalogue)
{
    if (session.scale)
    {
        return session.scale;
    }
    return detectedScale(scaleInputOf(session, {}, catalogue), catalogue);
}

} // namespace guitarcomposer::session
