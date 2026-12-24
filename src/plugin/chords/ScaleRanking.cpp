// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ScaleRanking.h"

#include "engine/text/Count.h"
#include "engine/text/Join.h"
#include "engine/theory/pitch/PitchClassSet.h"

#include <algorithm>
#include <cstddef>

namespace guitarcomposer::plugin
{

namespace
{

bool isSingleNote(const progression::Chord& chord)
{
    return theory::PitchClassSet::of(chord.midiNotes).size() == 1;
}

std::string recordedChordCountText(const std::span<const progression::Chord> chords)
{
    const auto noteCount = static_cast<std::size_t>(std::ranges::count_if(chords, isSingleNote));
    if (noteCount == 0)
    {
        return text::countText(chords.size(), "recorded chord");
    }
    if (noteCount == chords.size())
    {
        return text::countText(noteCount, "recorded note");
    }
    return std::to_string(chords.size()) + " recorded chords and notes";
}

} // namespace

std::vector<progression::Chord> scaleRankingChords(const ScaleRankingSource& rankingSource,
                                                   const session::Session& session)
{
    return rankingSource.recordedChords ? *rankingSource.recordedChords
                                        : session::chordsIn(session, rankingSource.sections);
}

std::string sectionsRankingText(const std::span<const std::string> sectionNames)
{
    if (sectionNames.empty())
    {
        return "Best fit for all sections";
    }
    return "Best fit for " + text::joined(sectionNames, ", ");
}

std::string recordedChordsRankingText(const std::span<const progression::Chord> chords)
{
    return "Best fit for " + recordedChordCountText(chords);
}

} // namespace guitarcomposer::plugin
