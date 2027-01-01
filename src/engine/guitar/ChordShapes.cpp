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

bool isNearCopyOf(const ChordShape& candidate, const ChordShape& listed)
{
    return isNearCopyOf(candidate.shape, listed.shape) ||
           (candidate.group == ShapeGroup::Generated && isNearCopyOf(listed.shape, candidate.shape));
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
    explicit ShapeListBuilder(std::vector<Shape> barreShapes) : barreShapes_(std::move(barreShapes)) {}

    [[nodiscard]] bool hasMaxVariedShapes() const { return variedShapes_.size() >= kMaxVariedShapes; }

    void addIfVaried(ChordShape candidate)
    {
        if (hasMaxVariedShapes() || isListed(candidate.shape) || isNearCopyOfVariedShape(candidate))
        {
            return;
        }
        variedShapes_.push_back(std::move(candidate));
    }

    void addNearCopies(std::vector<ChordShape> libraryShapes)
    {
        for (auto& candidate : libraryShapes)
        {
            if (!isListed(candidate.shape) && isNearCopyOfVariedShape(candidate))
            {
                nearCopies_.push_back(std::move(candidate));
            }
        }
    }

    void putFirstIfMissing(const Shape& shape, const LibraryContext& context)
    {
        if (isListed(shape))
        {
            return;
        }
        if (hasMaxVariedShapes())
        {
            variedShapes_.pop_back();
        }
        auto fingering = fingeringFor(shape, ShapeId::of(shape, context.profile.tuning), *context.library);
        variedShapes_.insert(variedShapes_.begin(),
                             {.shape = shape, .fingering = std::move(fingering), .group = ShapeGroup::Current});
    }

    std::vector<ChordShape> release()
    {
        auto shapes = std::move(variedShapes_);
        std::ranges::move(nearCopies_, std::back_inserter(shapes));
        return shapes;
    }

  private:
    [[nodiscard]] bool isListed(const Shape& shape) const
    {
        return std::ranges::contains(variedShapes_, shape, &ChordShape::shape) ||
               std::ranges::contains(nearCopies_, shape, &ChordShape::shape);
    }

    [[nodiscard]] bool isSmallerVersionOfBarreShape(const Shape& shape) const
    {
        return std::ranges::any_of(barreShapes_,
                                   [&](const Shape& barreShape) { return isSmallerVersionOf(shape, barreShape); });
    }

    [[nodiscard]] bool isNearCopyOfVariedShape(const ChordShape& candidate) const
    {
        return !isSmallerVersionOfBarreShape(candidate.shape) &&
               std::ranges::any_of(variedShapes_,
                                   [&](const ChordShape& variedShape) { return isNearCopyOf(candidate, variedShape); });
    }

    std::vector<Shape> barreShapes_;
    std::vector<ChordShape> variedShapes_;
    std::vector<ChordShape> nearCopies_;
};

} // namespace

std::vector<ChordShape> chordShapes(const theory::Chord& chord, const std::optional<Shape>& currentShape,
                                    const std::span<const LibraryEntry> entries, const LibraryContext& context)
{
    const auto listedChord = chord.withoutInversion();
    auto libraryShapes = libraryShapesForChord(theory::chordTones(listedChord, context.catalogue), entries, context);
    ShapeListBuilder shapes(barreShapesWithoutOpenStrings(libraryShapes));
    for (auto& shape : withFullerOpenShapes(libraryShapes, context.profile))
    {
        shapes.addIfVaried(std::move(shape));
    }
    if (!shapes.hasMaxVariedShapes())
    {
        for (auto& entry : generatedEntries(listedChord, context))
        {
            shapes.addIfVaried({.shape = std::move(entry.shape),
                                .fingering = std::move(entry.fingering),
                                .group = ShapeGroup::Generated});
        }
    }
    shapes.addNearCopies(std::move(libraryShapes));
    if (currentShape)
    {
        shapes.putFirstIfMissing(*currentShape, context);
    }
    return shapes.release();
}

} // namespace guitarcomposer::guitar
