// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/ChordShapes.h"

#include "engine/theory/chords/ChordTones.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <optional>
#include <ranges>
#include <utility>

namespace guitarcomposer::guitar
{
namespace
{

constexpr std::array kStandardBarreFamilies{'E', 'A'};

bool isStandardBarre(const Shape& shape, const Fingering& fingering, const std::int32_t rootPitchClass,
                     const LibraryContext& context)
{
    if (!fingering.hasIndexBarre())
    {
        return false;
    }
    const auto family = cagedFamilyForRoot(shape, rootPitchClass, context);
    return family && std::ranges::contains(kStandardBarreFamilies, *family);
}

ShapeGroup libraryGroup(const LibraryEntry& entry, const Shape& shape, const bool isBuiltOnChordRoot,
                        const std::int32_t rootPitchClass, const LibraryContext& context)
{
    if (entry.category == ShapeCategory::Common && isBuiltOnChordRoot)
    {
        return ShapeGroup::Common;
    }
    if (entry.category == ShapeCategory::Movable && isStandardBarre(shape, entry.fingering, rootPitchClass, context))
    {
        return ShapeGroup::StandardBarre;
    }
    return ShapeGroup::OtherLibrary;
}

bool isSameFretOrMuted(const std::int32_t fret, const std::int32_t fullShapeFret)
{
    return fret == fullShapeFret || !isSounding(fret);
}

bool isSmallerVersionOf(const Shape& shape, const Shape& fullShape)
{
    return shape != fullShape && std::ranges::equal(shape.frets, fullShape.frets, isSameFretOrMuted);
}

bool isNearCopyFret(const std::int32_t fret, const std::int32_t openShapeFret)
{
    const bool addedOpenString = !isSounding(openShapeFret) && fret == 0;
    return isSameFretOrMuted(fret, openShapeFret) || addedOpenString;
}

bool isNearCopyOf(const Shape& shape, const Shape& openShape)
{
    return openShape.usesOpenStrings() && std::ranges::equal(shape.frets, openShape.frets, isNearCopyFret);
}

bool isExcludedBy(const ChordShape& candidate, const ChordShape& listed, const LibraryNearCopies nearCopies)
{
    if (candidate.group == ShapeGroup::Generated)
    {
        return isNearCopyOf(candidate.shape, listed.shape) || isNearCopyOf(listed.shape, candidate.shape);
    }
    return nearCopies == LibraryNearCopies::Exclude && isNearCopyOf(candidate.shape, listed.shape);
}

auto listOrder(const ChordShape& chordShape)
{
    const auto fret = chordShape.group == ShapeGroup::StandardBarre ? chordShape.shape.lowestFret() : std::nullopt;
    return std::pair{chordShape.group, fret};
}

std::vector<ChordShape> libraryShapesForChord(const theory::ChordTones& tones,
                                              const std::span<const LibraryEntry> entries,
                                              const LibraryContext& context)
{
    std::vector<ChordShape> shapes;
    std::vector<ChordShape> shapesWithOtherRoot;
    for (const auto& entry : entries)
    {
        if (const auto distance = moveForEntry(entry, tones, NeckPosition::Any, context))
        {
            auto shape = entry.shape.movedBy(*distance);
            const bool isBuiltOnChordRoot = isBuiltOnRootAfterMove(entry, *distance, tones.root);
            const auto group = libraryGroup(entry, shape, isBuiltOnChordRoot, tones.root, context);
            auto& target = isBuiltOnChordRoot ? shapes : shapesWithOtherRoot;
            target.push_back({.shape = std::move(shape), .fingering = entry.fingering, .group = group});
        }
    }
    std::ranges::move(shapesWithOtherRoot, std::back_inserter(shapes));
    std::ranges::stable_sort(shapes, {}, listOrder);
    return shapes;
}

const ChordShape& fullerVersionWithSameBass(const ChordShape& openShape, const std::vector<ChordShape>& shapes,
                                            const Profile& profile)
{
    const auto bass = openShape.shape.bassPitchClass(profile);
    const auto fuller = std::ranges::find_if(shapes,
                                             [&](const ChordShape& chordShape)
                                             {
                                                 return isSmallerVersionOf(openShape.shape, chordShape.shape) &&
                                                        chordShape.shape.bassPitchClass(profile) == bass;
                                             });
    return fuller == shapes.end() ? openShape : *fuller;
}

std::vector<ChordShape> withFullerOpenShapes(const std::vector<ChordShape>& shapes, const Profile& profile)
{
    const auto fullerIfOpen = [&](const ChordShape& chordShape)
    {
        return chordShape.shape.usesOpenStrings() ? fullerVersionWithSameBass(chordShape, shapes, profile) : chordShape;
    };
    return shapes | std::views::transform(fullerIfOpen) | std::ranges::to<std::vector>();
}

std::vector<Shape> barreShapesWithoutOpenStrings(const std::vector<ChordShape>& shapes)
{
    std::vector<Shape> barreShapes;
    for (const auto& chordShape : shapes)
    {
        if (!chordShape.fingering.barres.empty() && !chordShape.shape.usesOpenStrings())
        {
            barreShapes.push_back(chordShape.shape);
        }
    }
    return barreShapes;
}

class ShapeListBuilder
{
  public:
    ShapeListBuilder(std::vector<Shape> barreShapes, const LibraryNearCopies nearCopies)
        : barreShapes_(std::move(barreShapes)), nearCopies_(nearCopies)
    {
    }

    [[nodiscard]] bool isFull() const { return shapes_.size() >= kMaxChordShapes; }

    void add(ChordShape candidate)
    {
        if (isFull() || isExcluded(candidate))
        {
            return;
        }
        shapes_.push_back(std::move(candidate));
    }

    void putFirstIfMissing(const Shape& shape, const LibraryContext& context)
    {
        if (isListed(shape))
        {
            return;
        }
        if (isFull())
        {
            shapes_.pop_back();
        }
        auto fingering = fingeringFor(shape, ShapeId::of(shape, context.profile.tuning), *context.library);
        shapes_.insert(shapes_.begin(),
                       {.shape = shape, .fingering = std::move(fingering), .group = ShapeGroup::Current});
    }

    std::vector<ChordShape> release() { return std::move(shapes_); }

  private:
    [[nodiscard]] bool isListed(const Shape& shape) const
    {
        return std::ranges::contains(shapes_, shape, &ChordShape::shape);
    }

    [[nodiscard]] bool isSmallerVersionOfBarreShape(const Shape& shape) const
    {
        return std::ranges::any_of(barreShapes_,
                                   [&](const Shape& barreShape) { return isSmallerVersionOf(shape, barreShape); });
    }

    [[nodiscard]] bool isExcluded(const ChordShape& candidate) const
    {
        if (isListed(candidate.shape))
        {
            return true;
        }
        return !isSmallerVersionOfBarreShape(candidate.shape) &&
               std::ranges::any_of(shapes_, [&](const ChordShape& listed)
                                   { return isExcludedBy(candidate, listed, nearCopies_); });
    }

    std::vector<Shape> barreShapes_;
    LibraryNearCopies nearCopies_;
    std::vector<ChordShape> shapes_;
};

} // namespace

std::vector<ChordShape> chordShapes(const theory::Chord& chord, const std::optional<Shape>& currentShape,
                                    const std::span<const LibraryEntry> entries, const LibraryContext& context,
                                    const LibraryNearCopies nearCopies)
{
    const auto listedChord = chord.withoutInversion();
    auto libraryShapes = libraryShapesForChord(theory::chordTones(listedChord, context.catalogue), entries, context);
    if (nearCopies == LibraryNearCopies::Exclude)
    {
        libraryShapes = withFullerOpenShapes(libraryShapes, context.profile);
    }
    ShapeListBuilder shapes(barreShapesWithoutOpenStrings(libraryShapes), nearCopies);
    for (auto& shape : libraryShapes)
    {
        shapes.add(std::move(shape));
    }
    if (!shapes.isFull())
    {
        for (auto& entry : generatedEntries(listedChord, context))
        {
            shapes.add({.shape = std::move(entry.shape),
                        .fingering = std::move(entry.fingering),
                        .group = ShapeGroup::Generated});
        }
    }
    if (currentShape)
    {
        shapes.putFirstIfMissing(*currentShape, context);
    }
    return shapes.release();
}

} // namespace guitarcomposer::guitar
