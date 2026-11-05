// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/ScaleFinder.h"

#include "engine/theory/Constants.h"
#include "engine/theory/Interval.h"
#include "engine/theory/Spelling.h"

#include <algorithm>
#include <cctype>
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

constexpr std::int32_t kFewestEvaluatedChordTones = 2;

bool containsIgnoringCase(const std::string_view text, const std::string_view search)
{
    return !std::ranges::search(text, search, [](const unsigned char a, const unsigned char b)
                                { return std::tolower(a) == std::tolower(b); })
                .empty();
}

bool nameContains(const ScaleType& type, const std::string_view search)
{
    const auto contains = [&](const std::string& name) { return containsIgnoringCase(name, search); };
    return contains(type.name) || std::ranges::any_of(type.aliases, contains);
}

std::string_view trimmed(const std::string_view text)
{
    constexpr std::string_view kSpaces = " \t";
    const auto first = text.find_first_not_of(kSpaces);
    if (first == std::string_view::npos)
    {
        return {};
    }
    return text.substr(first, text.find_last_not_of(kSpaces) - first + 1);
}

bool typePasses(const ScaleType& type, const ScaleFilters& filters)
{
    const auto search = trimmed(filters.nameSearch);
    return (filters.family.empty() || type.family == filters.family) &&
           (filters.moodTag.empty() || std::ranges::contains(type.tags, filters.moodTag)) &&
           (search.empty() || nameContains(type, search));
}

struct ChordTones
{
    PitchClassSet tones;
    std::int32_t root = 0;
};

std::vector<ChordTones> tonesOf(const std::vector<Chord>& chords)
{
    return chords |
           std::views::transform(
               [](const Chord& chord)
               { return ChordTones{.tones = chord.pitchClasses(), .root = chord.root().pitchClass()}; }) |
           std::ranges::to<std::vector>();
}

PitchClassSet materialNotes(const PitchClassSet notes, const std::vector<ChordTones>& chords)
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

void countChords(ScaleMatch& match, const PitchClassSet members, const std::vector<ChordTones>& chords,
                 const std::optional<std::int32_t> dominant)
{
    const std::int32_t tonic = match.scale.tonic().pitchClass();
    for (std::size_t index = 0; index < chords.size(); ++index)
    {
        const auto& [tones, root] = chords[index];
        if (tones.size() < kFewestEvaluatedChordTones)
        {
            continue;
        }
        ++match.evaluatedChords;
        if (!tones.isSubsetOf(members))
        {
            continue;
        }
        ++match.fittingChords;
        if (root == tonic)
        {
            ++match.tonicChords;
            if (index == 0)
            {
                match.firstChordIsTonic = true;
            }
        }
        if (root == dominant)
        {
            ++match.dominantChords;
        }
    }
}

ScaleMatch matchAgainst(const Scale& scale, const PitchClassSet members, const std::vector<ChordTones>& chords,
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

auto evidenceKey(const ScaleMatch& match, const bool hasMaterial)
{
    return std::tuple(hasMaterial && isLongScale(match), -match.matchedNotes.size(), -match.fittingChords,
                      !match.firstChordIsTonic, -match.tonicChords, -match.scale.type().commonness, !match.hasTonicNote,
                      -match.dominantChords, !match.hasDominantNote);
}

auto singleNoteKey(const ScaleMatch& match)
{
    return std::tuple(isLongScale(match), !match.hasTonicNote, -match.scale.type().commonness);
}

} // namespace

std::vector<ScaleMatch> findScales(const ScaleQuery& query, const Catalogue& catalogue)
{
    const auto& filters = query.filters;
    const auto required = materialNotes(filters.requiredNotes, tonesOf(filters.requiredChords));
    const auto chords = tonesOf(query.material.chords);
    const auto notes = materialNotes(query.material.notes, chords);

    std::vector<ScaleMatch> rows;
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
            rows.push_back(matchAgainst(Scale(tonicSpelling(root, type), type), members, chords, notes));
        }
    }

    const bool hasMaterial = !notes.empty();
    if (notes.size() == 1)
    {
        std::ranges::stable_sort(rows, {}, singleNoteKey);
    }
    else
    {
        std::ranges::stable_sort(rows, {}, [&](const ScaleMatch& match) { return evidenceKey(match, hasMaterial); });
    }
    return rows;
}

} // namespace guitarcomposer::theory
