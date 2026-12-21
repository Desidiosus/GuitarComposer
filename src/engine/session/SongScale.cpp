// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/SongScale.h"

namespace guitarcomposer::session
{

theory::ScaleInput scaleInputOf(const std::span<const progression::Chord> chords, const theory::Catalogue& catalogue)
{
    theory::ScaleInput input;
    for (const auto& progressionChord : chords)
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
    return detectedScale(scaleInputOf(chordsIn(session, {}), catalogue), catalogue);
}

} // namespace guitarcomposer::session
