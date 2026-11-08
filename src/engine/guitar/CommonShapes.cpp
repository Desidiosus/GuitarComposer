// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/CommonShapes.h"

#include "engine/data/JsonReader.h"
#include "engine/guitar/shapes/ShapeGenerator.h"
#include "engine/theory/Spelling.h"
#include "engine/theory/chords/ChordParser.h"
#include "engine/theory/chords/Naming.h"
#include "engine/theory/pitch/Interval.h"
#include "engine/theory/pitch/Note.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>

namespace guitarcomposer::guitar
{
namespace
{

using data::Json;
using data::LoadError;
using data::Reader;

constexpr auto kStandardId = "standard";
constexpr auto kFormat = "guitarcomposer.commonShapes";
constexpr std::array kGeneratedRoots{"C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

struct Candidate
{
    theory::Chord chord;
    RankedShape ranked;
};

std::expected<CommonShape, LoadError> readShape(const Reader& reader, const Json& entry, const std::string& path)
{
    auto name = reader.requiredString(entry, "name", path);
    if (!name)
    {
        return std::unexpected(name.error());
    }
    auto chord = theory::parsePlayableChord(*name);
    if (!chord)
    {
        return reader.fail(Reader::childPath(path, "name"), "\"" + *name + "\" is not a chord name");
    }
    auto frets = reader.integerList(entry, "frets", path, kMutedString, kFretLimit);
    if (!frets)
    {
        return std::unexpected(frets.error());
    }
    if (std::cmp_not_equal(frets->size(), kSupportedStringCount))
    {
        return reader.fail(Reader::childPath(path, "frets"),
                           "expected one value per string (" + std::to_string(kSupportedStringCount) + ")");
    }
    if (std::ranges::none_of(*frets, isSounding))
    {
        return reader.fail(Reader::childPath(path, "frets"), "expected at least one sounding string");
    }
    return CommonShape{.name = *std::move(name), .chord = *std::move(chord), .shape = Shape{*std::move(frets)}};
}

std::expected<CommonShapeList, LoadError> readList(const Reader& reader, const Json& entry, const std::string& path,
                                                   const TuningCatalogue& tunings)
{
    const auto tuningId = reader.requiredString(entry, "tuning", path);
    if (!tuningId)
    {
        return std::unexpected(tuningId.error());
    }
    const auto* tuning = tunings.find(*tuningId);
    if (tuning == nullptr)
    {
        return reader.fail(Reader::childPath(path, "tuning"), "unknown tuning \"" + *tuningId + "\"");
    }
    if (!isSupportedTuning(*tuning))
    {
        return reader.fail(Reader::childPath(path, "tuning"), "expected a six-string guitar tuning");
    }
    const auto shapes = reader.requiredArray(entry, "shapes", path);
    if (!shapes)
    {
        return std::unexpected(shapes.error());
    }

    CommonShapeList list{.tuning = *tuning, .shapes = {}};
    const auto shapesPath = Reader::childPath(path, "shapes");
    for (std::size_t index = 0; index < (*shapes)->size(); ++index)
    {
        const auto object = reader.objectAt(**shapes, index, shapesPath);
        if (!object)
        {
            return std::unexpected(object.error());
        }
        auto shape = readShape(reader, **object, Reader::itemPath(shapesPath, index));
        if (!shape)
        {
            return std::unexpected(shape.error());
        }
        list.shapes.push_back(*std::move(shape));
    }
    return list;
}

std::optional<RankedShape> easiestShape(const theory::Chord& chord, const Profile& profile, const ShapeSources& sources)
{
    const auto root = chord.root().pitchClass();
    auto shapes = generateShapes(chord, profile, sources);
    std::erase_if(shapes,
                  [&](const RankedShape& ranked) { return ranked.shape.stringsPlaying(root, profile).empty(); });
    const auto easiest = std::ranges::min_element(
        shapes, {}, [&](const RankedShape& ranked)
        { return std::pair{ranked.shape.bassPitchClass(profile) != root, ranked.difficulty}; });
    if (easiest == shapes.end())
    {
        return std::nullopt;
    }
    return *easiest;
}

std::vector<Candidate> easiestShapePerChord(const Profile& profile, const ShapeSources& sources,
                                            const std::function<bool()>& keepGoing)
{
    std::vector<Candidate> candidates;
    for (const auto* qualityId : kGeneratedCommonQualities)
    {
        const auto* quality = sources.catalogue->quality(qualityId);
        if (quality == nullptr)
        {
            throw std::logic_error(std::string("the chord catalogue has no quality \"") + qualityId + "\"");
        }
        for (const auto* rootName : kGeneratedRoots)
        {
            if (!keepGoing())
            {
                return candidates;
            }
            const auto root = theory::parseNote(rootName);
            if (!root)
            {
                throw std::logic_error(std::string("\"") + rootName + "\" is not a note");
            }
            const theory::Chord chord(*root, quality->formula);
            if (auto easiest = easiestShape(chord, profile, sources))
            {
                candidates.push_back({.chord = chord, .ranked = *std::move(easiest)});
            }
        }
    }
    return candidates;
}

std::optional<theory::Chord> chordFromNotes(const Shape& shape, const Profile& profile,
                                            const theory::Catalogue& catalogue)
{
    const auto named = theory::nameNotes(theory::NoteInput::fromMidi(shape.midiNotes(profile)), catalogue,
                                         theory::SpellingContext{}, {});
    if (!named || named->quality == nullptr)
    {
        return std::nullopt;
    }
    return theory::Chord(named->chord.root(), named->quality->formula, named->chord.bass());
}

std::optional<theory::Chord> chordForCandidate(const Candidate& candidate, const Profile& profile,
                                               const theory::Catalogue& catalogue)
{
    const auto& shape = candidate.ranked.shape;
    const auto rootPitchClass = candidate.chord.root().pitchClass();
    const auto bassPitchClass = shape.bassPitchClass(profile).value_or(rootPitchClass);
    if (bassPitchClass == rootPitchClass)
    {
        return candidate.chord;
    }
    const auto fromNotes = chordFromNotes(shape, profile, catalogue);
    if (fromNotes && fromNotes->root().pitchClass() == rootPitchClass)
    {
        return candidate.chord.withBass(
            theory::spellBass(candidate.chord, bassPitchClass, {}, theory::SpellingPolicy::ScaleAware));
    }
    return fromNotes;
}

bool sameChord(const theory::Chord& first, const theory::Chord& second)
{
    return first.pitchClasses() == second.pitchClasses() && first.bassPitchClass() == second.bassPitchClass();
}

} // namespace

std::expected<CommonShapes, LoadError> CommonShapes::fromJson(const std::string_view json,
                                                              const TuningCatalogue& tunings)
{
    const Reader reader("common shapes");
    CommonShapes loaded;
    const auto read = data::forEachEntry(
        reader, json, kFormat, "lists",
        [&](const Json& object, const std::string& path) -> std::expected<void, LoadError>
        {
            auto list = readList(reader, object, path, tunings);
            if (!list)
            {
                return std::unexpected(list.error());
            }
            if (loaded.listFor(list->tuning) != nullptr)
            {
                return reader.fail(Reader::childPath(path, "tuning"), "another list already has these string gaps");
            }
            loaded.lists_.push_back(*std::move(list));
            return {};
        });
    if (!read)
    {
        return std::unexpected(read.error());
    }

    const auto standard =
        std::ranges::find_if(loaded.lists_, [](const CommonShapeList& list) { return list.tuning.id == kStandardId; });
    if (standard == loaded.lists_.end())
    {
        return reader.fail("lists", "missing the standard list");
    }
    loaded.standardIndex_ = static_cast<std::size_t>(standard - loaded.lists_.begin());
    return loaded;
}

std::expected<CommonShapes, LoadError> CommonShapes::fromFile(const std::filesystem::path& path,
                                                              const TuningCatalogue& tunings)
{
    const auto text = data::readFile(path);
    if (!text)
    {
        return std::unexpected(text.error());
    }
    return fromJson(*text, tunings);
}

const CommonShapeList* CommonShapes::listFor(const Tuning& tuning) const
{
    return findListFor(lists_, tuning);
}

const CommonShapeList* findListFor(const std::span<const CommonShapeList> lists, const Tuning& tuning)
{
    const auto found =
        std::ranges::find_if(lists, [&](const CommonShapeList& list) { return sameStringGaps(list.tuning, tuning); });
    return found == lists.end() ? nullptr : &*found;
}

theory::Chord commonShapeChord(const CommonShape& shape, const Tuning& listTuning, const Tuning& tuning,
                               const std::int32_t capo, const theory::DisplayOptions& options)
{
    const auto lowest = std::ranges::find_if(shape.shape.frets, isSounding);
    const auto string = static_cast<std::int32_t>(lowest - shape.shape.frets.begin());
    const std::int32_t offset = tuning.openMidi(string) + capo - listTuning.openMidi(string);
    return theory::spelledChord(shape.chord.transposed(theory::intervalForSemitones(offset)), {}, options.spelling);
}

CommonShapeList generateCommonShapes(const Tuning& tuning, const CommonShapeList& standard,
                                     const theory::Catalogue& catalogue, const ShapeLibrary& library,
                                     const std::function<bool()>& keepGoing)
{
    CommonShapeList list{.tuning = tuning, .shapes = {}};
    const auto alreadyListed = [&](const CommonShape& shape)
    {
        const auto key = ShapeKey::of(shape.shape, tuning);
        return std::ranges::any_of(
            list.shapes, [&](const CommonShape& listed)
            { return ShapeKey::of(listed.shape, tuning) == key || sameChord(listed.chord, shape.chord); });
    };
    const auto addUnlisted = [&](CommonShape shape)
    {
        if (!alreadyListed(shape))
        {
            list.shapes.push_back(std::move(shape));
        }
    };

    for (const auto& grip : standard.shapes)
    {
        if (!ShapeKey::of(grip.shape, standard.tuning).fits(tuning))
        {
            continue;
        }
        auto chord = commonShapeChord(grip, standard.tuning, tuning, 0, {});
        auto name = theory::describeChord(chord, catalogue, {}).text;
        addUnlisted({.name = std::move(name), .chord = std::move(chord), .shape = grip.shape});
    }

    Profile profile;
    profile.tuning = tuning;
    profile.highestFret = kCommonShapeHighestFret;
    const ShapeSources sources{.catalogue = &catalogue, .library = &library, .known = nullptr, .weights = {}};
    auto candidates = easiestShapePerChord(profile, sources, keepGoing);
    std::ranges::stable_sort(candidates, {}, [](const Candidate& candidate) { return candidate.ranked.difficulty; });
    for (const auto& candidate : candidates)
    {
        if (list.shapes.size() >= kCommonShapeCount)
        {
            break;
        }
        if (auto chord = chordForCandidate(candidate, profile, catalogue))
        {
            auto name = theory::describeChord(*chord, catalogue, {}).text;
            addUnlisted({.name = std::move(name), .chord = *std::move(chord), .shape = candidate.ranked.shape});
        }
    }
    return list;
}

} // namespace guitarcomposer::guitar
