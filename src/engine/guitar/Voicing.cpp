// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/Voicing.h"

#include "engine/guitar/RepeatedChords.h"
#include "engine/guitar/shapes/Fingering.h"
#include "engine/guitar/shapes/NotePlacement.h"
#include "engine/guitar/shapes/Ranking.h"
#include "engine/theory/chords/ChordTones.h"
#include "engine/theory/chords/Naming.h"
#include "engine/theory/pitch/Arithmetic.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <ranges>
#include <span>
#include <tuple>
#include <utility>

namespace guitarcomposer::guitar
{

std::vector<std::int32_t> blockVoicing(const theory::Chord& chord)
{
    std::vector<std::int32_t> notes;
    if (const auto bass = chord.bass())
    {
        notes.push_back(kBassRegister + bass->pitchClass());
    }
    const std::int32_t root = kChordRegister + chord.root().pitchClass();
    for (const auto& interval : chord.formula())
    {
        notes.push_back(root + interval.semitones());
    }
    return notes;
}

namespace
{

struct KnownCandidate
{
    Shape shape;
    double score = 0.0;
    std::int32_t lowestFret = 0;
};

bool playsChordOverBass(const theory::NoteInput& sounding, const theory::ChordTones& tones)
{
    return sounding.bassPitchClass == tones.bass.value_or(tones.root) && sounding.pitchClasses.contains(tones.root) &&
           sounding.pitchClasses.isSubsetOf(tones.allowed) && tones.required.isSubsetOf(sounding.pitchClasses);
}

std::optional<theory::NoteInput> soundingNotes(const Shape& shape, const Profile& profile)
{
    const auto notes = shape.midiNotes(profile);
    if (notes.empty())
    {
        return std::nullopt;
    }
    return theory::NoteInput::fromMidi(notes);
}

std::vector<Shape> openShapeForChord(const Shape& shape, const theory::ChordTones& tones, const Profile& profile)
{
    if (const auto sounding = soundingNotes(shape, profile);
        !sounding || !shape.fitsOnNeck(profile) || !playsChordOverBass(*sounding, tones))
    {
        return {};
    }
    return {shape};
}

std::vector<Shape> movedShapesForChord(const Shape& pattern, const theory::ChordTones& tones, const Profile& profile)
{
    const auto atFirstFret = pattern.movedBy(kFirstFret);
    const auto sounding = soundingNotes(atFirstFret, profile);
    if (!sounding)
    {
        return {};
    }
    const std::int32_t shift = theory::pitchClassOf(tones.bass.value_or(tones.root) - sounding->bassPitchClass);
    const auto shifted = theory::NoteInput::fromPitchClasses(sounding->pitchClasses.transposed(shift),
                                                             theory::pitchClassOf(sounding->bassPitchClass + shift));
    if (!playsChordOverBass(shifted, tones))
    {
        return {};
    }
    std::vector<Shape> shapes;
    for (auto moved = atFirstFret.movedBy(shift); moved.fitsOnNeck(profile);
         moved = moved.movedBy(theory::kSemitonesPerOctave))
    {
        shapes.push_back(moved);
    }
    return shapes;
}

std::vector<Shape> knownShapesForChord(const ShapeId& id, const theory::ChordTones& tones, const Profile& profile)
{
    if (!id.matchesTuning(profile.tuning))
    {
        return {};
    }
    return id.movable() ? movedShapesForChord(id.pattern(), tones, profile)
                        : openShapeForChord(id.pattern(), tones, profile);
}

ShapeTraits knownTraits(const Shape& shape, const theory::ChordTones& tones, const Profile& profile)
{
    const auto sounding = theory::NoteInput::fromMidi(shape.midiNotes(profile)).pitchClasses;
    return {.rootInBass = true,
            .dyad = isDyad(tones),
            .omitted = theory::omittedIntervals(tones, sounding),
            .familiarity = Familiarity::Known};
}

std::optional<Fingering> fingeringWithinMaxFingers(const Shape& shape, const VoicingSetup& setup,
                                                   const Profile& profile)
{
    const auto* stored =
        setup.library != nullptr ? setup.library->fingeringFor(ShapeId::of(shape, profile.tuning)) : nullptr;
    return storedOrFingered(shape, stored, profile.maxFingers);
}

std::optional<KnownCandidate> scoredKnown(Shape shape, const theory::ChordTones& tones, const VoicingSetup& setup,
                                          const Profile& profile)
{
    const auto fingering = fingeringWithinMaxFingers(shape, setup, profile);
    if (!fingering)
    {
        return std::nullopt;
    }
    const double score = scoreShape(shape, *fingering, knownTraits(shape, tones, profile), profile, {}).score;
    const std::int32_t lowestFret = shape.lowestFret().value_or(0);
    return KnownCandidate{.shape = std::move(shape), .score = score, .lowestFret = lowestFret};
}

std::optional<Shape> bestKnownShape(const theory::Chord& chord, const theory::Catalogue& catalogue,
                                    const VoicingSetup& setup)
{
    const auto profile = setup.profile.clamped();
    const auto tones = theory::chordTones(chord, &catalogue);
    std::optional<KnownCandidate> best;
    for (const auto& id : setup.known)
    {
        for (auto& shape : knownShapesForChord(id, tones, profile))
        {
            if (auto candidate = scoredKnown(std::move(shape), tones, setup, profile);
                candidate &&
                (!best || std::tie(candidate->score, candidate->lowestFret) < std::tie(best->score, best->lowestFret)))
            {
                best = std::move(candidate);
            }
        }
    }
    return std::move(best).transform([](KnownCandidate&& found) { return std::move(found.shape); });
}

std::ptrdiff_t sharedNoteCount(const std::span<const std::int32_t> notes, const std::span<const std::int32_t> others)
{
    return std::ranges::count_if(notes,
                                 [others](const std::int32_t note) { return std::ranges::contains(others, note); });
}

std::int32_t nearestGapSum(const std::span<const std::int32_t> notes, const std::span<const std::int32_t> others)
{
    std::int32_t sum = 0;
    for (const std::int32_t note : notes)
    {
        sum += std::ranges::min(
            others | std::views::transform([note](const std::int32_t other) { return std::abs(note - other); }));
    }
    return sum;
}

std::optional<Shape> knownOrBestShape(const theory::Chord& chord, const theory::Catalogue& catalogue,
                                      const VoicingSetup& setup)
{
    if (auto known = bestKnownShape(chord, catalogue, setup))
    {
        return known;
    }
    auto unknownOnly = setup.sources(catalogue, 1);
    unknownOnly.known = nullptr;
    return bestShape(chord, setup.profile, unknownOnly)
        .transform([](RankedShape&& ranked) { return std::move(ranked.shape); });
}

} // namespace

VoicedChord voiceChord(const theory::Chord& chord, const theory::Catalogue& catalogue, const VoicingSetup& setup)
{
    auto best = knownOrBestShape(chord, catalogue, setup);
    if (!best)
    {
        return {.notes = blockVoicing(chord), .shape = std::nullopt};
    }
    return {.notes = best->midiNotes(setup.profile.clamped()), .shape = std::move(best)};
}

std::optional<Shape> placeNotesForOneHand(const std::span<const std::int32_t> midiNotes, const VoicingSetup& setup)
{
    const auto profile = setup.profile.clamped();
    const auto isPlayable = [&](const Shape& shape)
    { return shape.span() <= profile.maxSpan && fingeringWithinMaxFingers(shape, setup, profile); };
    const auto isPlayableWithoutInnerMutedStrings = [&](const Shape& shape)
    { return shape.innerMutedCount() == 0 && isPlayable(shape); };
    return bestAllowedPlacement(midiNotes, profile, isPlayableWithoutInnerMutedStrings)
        .or_else([&] { return bestAllowedPlacement(midiNotes, profile, isPlayable); });
}

std::size_t closestCandidate(const std::span<const std::vector<std::int32_t>> candidates,
                             const std::span<const std::int32_t> played)
{
    const auto distanceKey = [played](const std::vector<std::int32_t>& candidate)
    {
        return std::tuple{std::ranges::min(candidate) != std::ranges::min(played), -sharedNoteCount(candidate, played),
                          nearestGapSum(played, candidate) + nearestGapSum(candidate, played)};
    };
    const auto closest = std::ranges::min_element(candidates, {}, distanceKey);
    return static_cast<std::size_t>(closest - candidates.begin());
}

std::optional<VoicedChord> closestVoicing(const theory::Chord& chord, const std::span<const std::int32_t> played,
                                          const theory::Catalogue& catalogue, const VoicingSetup& setup)
{
    auto shapes = generateShapes(chord, setup.profile, setup.sources(catalogue, kDefaultShapeLimit));
    if (shapes.empty())
    {
        return std::nullopt;
    }
    const auto profile = setup.profile.clamped();
    const auto candidates =
        shapes |
        std::views::transform([&profile](const RankedShape& ranked) { return ranked.shape.midiNotes(profile); }) |
        std::ranges::to<std::vector>();
    const std::size_t closest = closestCandidate(candidates, played);
    return VoicedChord{.notes = candidates[closest], .shape = std::move(shapes[closest].shape)};
}

VoicedChords voiceChords(const std::vector<theory::Chord>& chords, const theory::Catalogue& catalogue,
                         const VoicingSetup& setup)
{
    auto each =
        perDistinctChord(chords, [&](const theory::Chord& chord) { return voiceChord(chord, catalogue, setup); });
    VoicedChords voiced;
    for (std::size_t index = 0; index < each.size(); ++index)
    {
        if (!each[index].shape)
        {
            voiced.unvoiced.push_back(index);
        }
        voiced.notes.push_back(std::move(each[index].notes));
    }
    return voiced;
}

} // namespace guitarcomposer::guitar
