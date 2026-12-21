// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/scales/ScaleFinder.h"

#include "engine/text/Search.h"
#include "engine/theory/Constants.h"
#include "engine/theory/Spelling.h"
#include "engine/theory/pitch/Interval.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <string_view>
#include <tuple>
#include <utility>

namespace guitarcomposer::theory
{
namespace
{

bool nameContains(const ScaleType& type, const std::string_view search)
{
    const auto contains = [&](const std::string& name) { return text::containsIgnoringCase(name, search); };
    return contains(type.name) || std::ranges::any_of(type.aliases, contains);
}

bool typePasses(const ScaleType& type, const ScaleFilters& filters)
{
    const auto search = text::trimmed(filters.nameSearch);
    return (filters.family.empty() || type.family == filters.family) &&
           (filters.moodTag.empty() || std::ranges::contains(type.tags, filters.moodTag)) && nameContains(type, search);
}

struct ChordPitchClasses
{
    PitchClassSet tones;
    std::int32_t root = 0;
};

std::vector<ChordPitchClasses> tonesOf(const std::vector<Chord>& chords)
{
    return chords |
           std::views::transform(
               [](const Chord& chord)
               { return ChordPitchClasses{.tones = chord.pitchClasses(), .root = chord.root().pitchClass()}; }) |
           std::ranges::to<std::vector>();
}

PitchClassSet notesWithChordTones(const PitchClassSet notes, const std::vector<ChordPitchClasses>& chords)
{
    PitchClassSet all = notes;
    for (const auto& [tones, root] : chords)
    {
        all = all | tones;
    }
    return all;
}

std::optional<std::int32_t> dominantOf(const Scale& scale)
{
    if (!std::ranges::contains(scale.type().formula, kPerfectFifth))
    {
        return std::nullopt;
    }
    return transpose(scale.tonic(), kPerfectFifth).pitchClass();
}

void countChords(ScaleMatch& match, const PitchClassSet members, const std::vector<ChordPitchClasses>& chords,
                 const std::optional<std::int32_t> dominant)
{
    const std::int32_t tonic = match.scale.tonic().pitchClass();
    for (const auto& [tones, root] : chords)
    {
        if (tones.size() < kFewestChordPitchClasses)
        {
            continue;
        }
        const bool firstEvaluated = match.evaluatedChordCount == 0;
        ++match.evaluatedChordCount;
        if (!tones.isSubsetOf(members))
        {
            continue;
        }
        ++match.fittingChordCount;
        if (root == tonic)
        {
            ++match.tonicChordCount;
            if (firstEvaluated)
            {
                match.firstChordIsTonic = true;
            }
        }
        if (root == dominant)
        {
            ++match.dominantChordCount;
        }
    }
}

ScaleMatch matchAgainst(const Scale& scale, const PitchClassSet members, const std::vector<ChordPitchClasses>& chords,
                        const PitchClassSet notes)
{
    const auto dominant = dominantOf(scale);
    const auto matched = notes & members;
    ScaleMatch match{.scale = scale,
                     .matchedNotes = matched,
                     .otherNotes = notes - members,
                     .hasTonicNote = matched.contains(scale.tonic().pitchClass()),
                     .hasDominantNote = dominant && matched.contains(*dominant)};
    countChords(match, members, chords, dominant);
    return match;
}

bool missesAllNotes(const PitchClassSet members, const PitchClassSet notes)
{
    return !notes.empty() && (notes & members).empty();
}

bool isLongScale(const ScaleMatch& match)
{
    return std::cmp_greater(match.scale.size(), kLettersPerOctave);
}

auto rankingKey(const ScaleMatch& match, const bool hasInput)
{
    return std::tuple(hasInput && isLongScale(match), -match.matchedNotes.size(), -match.fittingChordCount,
                      !match.firstChordIsTonic, -match.tonicChordCount, -match.scale.type().commonness,
                      !match.hasTonicNote, -match.dominantChordCount, !match.hasDominantNote);
}

auto singleNoteKey(const ScaleMatch& match)
{
    return std::tuple(isLongScale(match), !match.hasTonicNote, -match.scale.type().commonness);
}

} // namespace

std::vector<ScaleMatch> findScales(const ScaleQuery& query, const Catalogue& catalogue)
{
    const auto& filters = query.filters;
    const auto required = notesWithChordTones(filters.requiredNotes, tonesOf(filters.requiredChords));
    const auto chords = tonesOf(query.input.chords);
    const auto notes = notesWithChordTones(query.input.notes, chords);

    std::vector<ScaleMatch> matches;
    for (const auto& type : catalogue.scales())
    {
        if (!typePasses(type, filters))
        {
            continue;
        }
        for (std::int32_t root = 0; root < kSemitonesPerOctave; ++root)
        {
            if (filters.root && *filters.root != root)
            {
                continue;
            }
            const auto members = type.mask.transposed(root);
            if (!required.isSubsetOf(members) || missesAllNotes(members, notes))
            {
                continue;
            }
            matches.push_back(matchAgainst(Scale(tonicSpelling(root, type), type), members, chords, notes));
        }
    }

    const bool hasInput = !notes.empty();
    if (notes.size() == 1)
    {
        std::ranges::stable_sort(matches, {}, singleNoteKey);
    }
    else
    {
        std::ranges::stable_sort(matches, {}, [&](const ScaleMatch& match) { return rankingKey(match, hasInput); });
    }
    return matches;
}

} // namespace guitarcomposer::theory
