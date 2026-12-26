// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/Voicing.h"

#include "engine/guitar/CommonShapes.h"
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

constexpr std::int32_t kMinFullShapeStrings = 4;
constexpr std::int32_t kFifthString = 1;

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

bool hasChordBass(const RankedShape& ranked)
{
    return ranked.traits.rootInBass;
}

bool isFullShapeWithChordBass(const RankedShape& ranked)
{
    return hasChordBass(ranked) && ranked.shape.soundingCount() >= kMinFullShapeStrings &&
           ranked.shape.innerMutedCount() == 0;
}

bool canMoveUpNeck(const Shape& commonShape)
{
    const auto bassString = commonShape.mutedBassCount();
    return !commonShape.usesOpenStrings() || (bassString <= kFifthString && commonShape.fretOn(bassString) == 0);
}

bool isCommonShape(const Shape& shape, const CommonShapeList& list)
{
    const auto id = ShapeId::of(shape, list.tuning);
    return std::ranges::any_of(list.shapes,
                               [&](const CommonShape& commonShape)
                               {
                                   return commonShape.shape == shape ||
                                          (canMoveUpNeck(commonShape.shape) &&
                                           ShapeId::of(commonShape.shape.movedBy(kFirstFret), list.tuning) == id);
                               });
}

bool matchesAboveBass(const Shape& shapeOverBass, const Shape& commonShape)
{
    const auto highestString = commonShape.stringCount() - 1;
    return std::ranges::all_of(std::views::iota(shapeOverBass.mutedBassCount() + 1, commonShape.stringCount()),
                               [&](const std::int32_t string)
                               {
                                   return shapeOverBass.fretOn(string) == commonShape.fretOn(string) ||
                                          (string == highestString && !shapeOverBass.sounds(string));
                               });
}

std::vector<RankedShape> commonShapesForChord(const theory::Chord& chord, const theory::Catalogue& catalogue,
                                              const VoicingSetup& setup)
{
    const auto* list = setup.commonShapes != nullptr ? setup.commonShapes->listFor(setup.profile.tuning) : nullptr;
    if (list == nullptr)
    {
        return {};
    }
    const auto sources = setup.sources(catalogue, kDefaultShapeLimit);
    auto common = generateShapes(chord.withoutBass(), setup.profile, sources);
    std::erase_if(common, [list](const RankedShape& ranked)
                  { return !isFullShapeWithChordBass(ranked) || !isCommonShape(ranked.shape, *list); });
    if (!chord.bass())
    {
        return common;
    }
    auto shapesOverBass = generateShapes(chord, setup.profile, sources);
    std::erase_if(shapesOverBass,
                  [&common](const RankedShape& shapeOverBass)
                  {
                      return !isFullShapeWithChordBass(shapeOverBass) ||
                             std::ranges::none_of(common, [&shapeOverBass](const RankedShape& ranked)
                                                  { return matchesAboveBass(shapeOverBass.shape, ranked.shape); });
                  });
    return shapesOverBass;
}

Shape shapeOf(RankedShape&& ranked)
{
    return std::move(ranked.shape);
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
    return bestShape(chord, setup.profile, unknownOnly).transform(shapeOf);
}

std::optional<Shape> nearestCommonShape(const theory::Chord& chord, const std::span<const std::int32_t> played,
                                        const theory::Catalogue& catalogue, const VoicingSetup& setup)
{
    auto shapes = commonShapesForChord(chord, catalogue, setup);
    if (shapes.empty())
    {
        return std::nullopt;
    }
    const auto keptNoteCount = [&played, profile = setup.profile.clamped()](const RankedShape& ranked)
    {
        const auto notes = ranked.shape.midiNotes(profile);
        return std::ranges::count_if(played,
                                     [&notes](const std::int32_t note) { return std::ranges::contains(notes, note); });
    };
    return shapeOf(std::move(*std::ranges::max_element(shapes, {}, keptNoteCount)));
}

std::optional<Shape> bestShapeWhere(const theory::Chord& chord, const theory::Catalogue& catalogue,
                                    const VoicingSetup& setup, bool (*isAllowed)(const RankedShape&))
{
    auto shapes = generateShapes(chord, setup.profile, setup.sources(catalogue, kDefaultShapeLimit));
    const auto best = std::ranges::find_if(shapes, isAllowed);
    return best == shapes.end() ? std::nullopt : std::optional(std::move(best->shape));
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

std::optional<Shape> nearestCommonOrBestShape(const theory::Chord& chord, const std::span<const std::int32_t> played,
                                              const theory::Catalogue& catalogue, const VoicingSetup& setup)
{
    return nearestCommonShape(chord, played, catalogue, setup)
        .or_else([&] { return bestShapeWhere(chord, catalogue, setup, hasChordBass); })
        .or_else([&] { return bestShape(chord, setup.profile, setup.sources(catalogue, 1)).transform(shapeOf); });
}

std::optional<Shape> nearestCommonOrBestFullShape(const theory::Chord& chord,
                                                  const std::span<const std::int32_t> played,
                                                  const theory::Catalogue& catalogue, const VoicingSetup& setup)
{
    return nearestCommonShape(chord, played, catalogue, setup)
        .or_else([&] { return bestShapeWhere(chord, catalogue, setup, isFullShapeWithChordBass); });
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
