// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/shapes/NotePlacement.h"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ranges>
#include <tuple>
#include <utility>
#include <vector>

namespace guitarcomposer::guitar
{

namespace
{

std::int32_t lowestOn(const Profile& profile, const std::int32_t string)
{
    return profile.tuning.openMidi(string) + profile.capo;
}

std::int32_t highestOn(const Profile& profile, const std::int32_t string)
{
    return profile.tuning.openMidi(string) + profile.highestFret;
}

std::optional<std::int32_t> fretFor(const Profile& profile, const std::int32_t note, const std::int32_t string)
{
    if (note < lowestOn(profile, string) || note > highestOn(profile, string))
    {
        return std::nullopt;
    }
    return note - lowestOn(profile, string);
}

using Rank = std::tuple<bool, std::int32_t, std::int32_t, const std::vector<std::int32_t>&>;

Rank rank(const Shape& shape, const std::int32_t maxSpan)
{
    const auto span = shape.span();
    const auto lowest = shape.lowestFret().value_or(0);
    if (span > maxSpan)
    {
        return {true, span, lowest, shape.frets};
    }
    return {false, lowest, span, shape.frets};
}

class Search
{
  public:
    Search(const Profile& profile, const std::span<const std::int32_t> notes)
        : profile_(profile), notes_(notes), current_(Shape::muted(profile.tuning.stringCount()))
    {
    }

    std::optional<Shape> best()
    {
        place(0);
        return best_;
    }

  private:
    void place(const std::size_t index)
    {
        if (index == notes_.size())
        {
            if (!best_ || rank(current_, profile_.maxSpan) < rank(*best_, profile_.maxSpan))
            {
                best_ = current_;
            }
            return;
        }
        for (std::int32_t string = 0; string < current_.stringCount(); ++string)
        {
            auto& fret = current_.frets[static_cast<std::size_t>(string)];
            const auto wanted = fretFor(profile_, notes_[index], string);
            if (isSounding(fret) || !wanted)
            {
                continue;
            }
            fret = *wanted;
            place(index + 1);
            fret = kMutedString;
        }
    }

    const Profile& profile_;
    std::span<const std::int32_t> notes_;
    Shape current_;
    std::optional<Shape> best_;
};

using IndexSet = std::uint32_t;

bool contains(const IndexSet set, const std::size_t index)
{
    return (set >> index & 1U) != 0;
}

auto indexesIn(const IndexSet set, const std::size_t count)
{
    return std::views::iota(std::size_t{0}, count) |
           std::views::filter([set](const std::size_t index) { return contains(set, index); });
}

IndexSet stringsReaching(const Profile& profile, const std::int32_t note)
{
    IndexSet strings = 0;
    for (std::int32_t string = 0; string < profile.tuning.stringCount(); ++string)
    {
        if (fretFor(profile, note, string))
        {
            strings |= 1U << string;
        }
    }
    return strings;
}

IndexSet stringsReachedBy(const IndexSet notes, const std::vector<IndexSet>& stringsPerNote)
{
    IndexSet strings = 0;
    for (const auto note : indexesIn(notes, stringsPerNote.size()))
    {
        strings |= stringsPerNote[note];
    }
    return strings;
}

// A placement fails exactly when some group of notes reaches fewer strings than it has notes.
IndexSet smallestClashingGroup(const std::vector<IndexSet>& stringsPerNote)
{
    const auto groups = std::views::iota(IndexSet{1}, IndexSet{1} << stringsPerNote.size());
    const auto clashes = [&](const IndexSet group)
    { return std::popcount(stringsReachedBy(group, stringsPerNote)) < std::popcount(group); };
    return std::ranges::min(groups | std::views::filter(clashes), {},
                            [](const IndexSet group) { return std::popcount(group); });
}

NoPlacement sameStringClash(const std::span<const std::int32_t> notes, const Profile& profile)
{
    const auto stringsPerNote =
        notes | std::views::transform([&](const std::int32_t note) { return stringsReaching(profile, note); }) |
        std::ranges::to<std::vector>();
    const auto group = smallestClashingGroup(stringsPerNote);
    auto clashingNotes = indexesIn(group, notes.size()) |
                         std::views::transform([&](const std::size_t index) { return notes[index]; }) |
                         std::ranges::to<std::vector>();
    std::ranges::sort(clashingNotes);
    auto strings =
        indexesIn(stringsReachedBy(group, stringsPerNote), static_cast<std::size_t>(profile.tuning.stringCount())) |
        std::views::transform([](const std::size_t string) { return static_cast<std::int32_t>(string); }) |
        std::ranges::to<std::vector>();
    return {.problem = PlacementProblem::SameString,
            .midi = 0,
            .clash = {.notes = std::move(clashingNotes), .strings = std::move(strings)}};
}

std::optional<NoPlacement> outOfReach(std::span<const std::int32_t> notes, const Profile& profile)
{
    if (notes.empty())
    {
        return std::nullopt;
    }
    const auto strings = std::views::iota(0, profile.tuning.stringCount());
    const auto lowest = std::ranges::min(
        strings | std::views::transform([&](const std::int32_t string) { return lowestOn(profile, string); }));
    const auto highest = std::ranges::max(
        strings | std::views::transform([&](const std::int32_t string) { return highestOn(profile, string); }));
    const auto [low, high] = std::ranges::minmax(notes);
    if (low < lowest)
    {
        return NoPlacement{.problem = PlacementProblem::TooLow, .midi = low, .clash = {}};
    }
    if (high > highest)
    {
        return NoPlacement{.problem = PlacementProblem::TooHigh, .midi = high, .clash = {}};
    }
    return std::nullopt;
}

} // namespace

std::expected<Shape, NoPlacement> placeNotes(const std::span<const std::int32_t> midiNotes, const Profile& profile)
{
    if (std::cmp_greater(midiNotes.size(), profile.tuning.stringCount()))
    {
        return std::unexpected(NoPlacement{.problem = PlacementProblem::TooManyNotes, .midi = 0, .clash = {}});
    }
    if (const auto problem = outOfReach(midiNotes, profile))
    {
        return std::unexpected(*problem);
    }
    if (auto shape = Search(profile, midiNotes).best())
    {
        return *std::move(shape);
    }
    return std::unexpected(sameStringClash(midiNotes, profile));
}

} // namespace guitarcomposer::guitar
