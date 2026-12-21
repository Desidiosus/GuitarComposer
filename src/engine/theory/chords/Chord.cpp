// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/chords/Chord.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace guitarcomposer::theory
{

Chord::Chord(const Note root, std::vector<Interval> formula, const std::optional<Note> bass)
    : root_(root), formula_(std::move(formula)), bass_(bass)
{
    formula_.emplace_back(1);
    std::ranges::sort(formula_);
    const auto duplicates = std::ranges::unique(formula_);
    formula_.erase(duplicates.begin(), duplicates.end());

    if (bass_ && bass_->pitchClass() == root_.pitchClass())
    {
        bass_.reset();
    }
}

std::vector<Note> Chord::notes() const
{
    std::vector<Note> result;
    for (const auto& interval : formula_)
    {
        result.push_back(transpose(root_, interval));
    }
    return result;
}

PitchClassSet Chord::rootRelativeMask() const
{
    return pitchClassMask(formula_);
}

PitchClassSet Chord::pitchClasses() const
{
    auto set = rootRelativeMask().transposed(root_.pitchClass());
    if (bass_)
    {
        set = set.with(bass_->pitchClass());
    }
    return set;
}

std::int32_t Chord::bassPitchClass() const
{
    return bass_ ? bass_->pitchClass() : root_.pitchClass();
}

std::optional<Interval> Chord::bassInterval() const
{
    if (!bass_)
    {
        return std::nullopt;
    }
    return intervalBetween(root_, *bass_);
}

bool Chord::hasInterval(const Interval interval) const
{
    return std::ranges::binary_search(formula_, interval);
}

Chord Chord::withBass(const std::optional<Note> bass) const
{
    return {root_, formula_, bass};
}

Chord Chord::withoutBass() const
{
    return {root_, formula_};
}

Chord Chord::withoutInversion() const
{
    auto rootPosition = withoutBass();
    return rootPosition.pitchClasses().contains(bassPitchClass()) ? rootPosition : *this;
}

Chord Chord::transposed(const Interval interval) const
{
    const auto bass = bass_.transform([&](const Note note) { return transpose(note, interval); });
    return {transpose(root_, interval), formula_, bass};
}

} // namespace guitarcomposer::theory
