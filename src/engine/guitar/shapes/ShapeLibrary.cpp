// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/shapes/ShapeLibrary.h"

#include "engine/data/JsonReader.h"
#include "engine/guitar/instrument/Profile.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <ranges>
#include <utility>

namespace guitarcomposer::guitar
{
namespace
{

using data::Json;
using data::LoadError;
using data::Reader;

constexpr std::int32_t kNoBarre = -1;

std::expected<std::vector<std::int32_t>, LoadError> integers(const Reader& reader, const Json& entry,
                                                             const std::string& key, const std::string& path,
                                                             const std::int32_t strings, const std::int32_t min,
                                                             const std::int32_t max)
{
    auto values = reader.integerList(entry, key, path, min, max);
    if (values && std::cmp_not_equal(values->size(), strings))
    {
        return reader.fail(path + "." + key, "expected one value per string (" + std::to_string(strings) + ")");
    }
    return values;
}

std::vector<Barre> barresFrom(const std::vector<std::int32_t>& perString, const std::vector<std::int32_t>& fingers,
                              const bool includeNutBarres)
{
    std::map<std::int32_t, Barre> byFret;
    for (std::size_t string = 0; string < perString.size(); ++string)
    {
        const std::int32_t fret = perString[string];
        if (fret == kNoBarre || (fret == 0 && !includeNutBarres))
        {
            continue;
        }
        const auto index = static_cast<std::int32_t>(string);
        auto& barre =
            byFret.try_emplace(fret, Barre{.firstString = index, .lastString = index, .finger = fingers[string]})
                .first->second;
        barre.lastString = index;
    }

    std::vector<Barre> barres;
    for (const auto& barre : byFret | std::views::values)
    {
        if (barre.firstString != barre.lastString)
        {
            barres.push_back(barre);
        }
    }
    std::ranges::sort(barres, {}, &Barre::firstString);
    return barres;
}

std::vector<std::size_t> addableOpenStrings(const LibraryShape& shape, const theory::ChordQuality& quality)
{
    const auto& frets = shape.shape.frets;
    const auto root = static_cast<std::size_t>(shape.rootString);
    const auto tones = quality.mask.transposed(shape.tuning.openMidi(shape.rootString) + frets[root]);
    const auto lowestSounding = std::ranges::find_if(frets, isSounding);

    std::vector<std::size_t> strings;
    for (auto string = static_cast<std::size_t>(lowestSounding - frets.begin()) + 1; string < frets.size(); ++string)
    {
        if (frets[string] == kMutedString && tones.contains(shape.tuning.openMidi(static_cast<std::int32_t>(string))))
        {
            strings.push_back(string);
        }
    }
    return strings;
}

void registerOpenStringExtensions(const LibraryShape& entry, const theory::ChordQuality& quality,
                                  std::map<ShapeKey, Fingering>& fingerings)
{
    const auto candidates = addableOpenStrings(entry, quality);
    for (std::size_t subset = 1; subset < std::size_t{1} << candidates.size(); ++subset)
    {
        Shape extended = entry.shape;
        for (std::size_t bit = 0; bit < candidates.size(); ++bit)
        {
            if ((subset >> bit) & 1U)
            {
                extended.frets[candidates[bit]] = 0;
            }
        }
        fingerings.try_emplace(ShapeKey::of(extended, entry.tuning), entry.openFingering);
    }
}

std::optional<std::string> mutedStringError(const std::vector<std::int32_t>& frets,
                                            const std::vector<std::int32_t>& fingers,
                                            const std::vector<std::int32_t>& openFingers,
                                            const std::vector<std::int32_t>& barres)
{
    for (std::size_t string = 0; string < frets.size(); ++string)
    {
        if (frets[string] == kMutedString &&
            (fingers[string] != 0 || openFingers[string] != 0 || barres[string] != kNoBarre))
        {
            return "string " + std::to_string(string) + " is muted but has a finger or barre";
        }
    }
    return std::nullopt;
}

std::expected<LibraryShape, LoadError> readShape(const Reader& reader, const Json& entry, const std::string& path,
                                                 const TuningCatalogue& tunings, const theory::Catalogue& chords)
{
    LibraryShape shape;
    auto quality = reader.requiredString(entry, "quality", path);
    if (!quality)
    {
        return std::unexpected(quality.error());
    }
    if (chords.quality(*quality) == nullptr)
    {
        return reader.fail(path + ".quality", "unknown quality \"" + *quality + "\"");
    }
    shape.quality = std::move(*quality);

    const auto tuningId = reader.requiredString(entry, "tuning", path);
    if (!tuningId)
    {
        return std::unexpected(tuningId.error());
    }
    const auto* tuning = tunings.find(*tuningId);
    if (tuning == nullptr)
    {
        return reader.fail(path + ".tuning", "unknown tuning \"" + *tuningId + "\"");
    }
    shape.tuning = *tuning;
    const std::int32_t strings = shape.tuning.stringCount();

    const auto frets = integers(reader, entry, "frets", path, strings, kMutedString, kFretLimit);
    if (!frets)
    {
        return std::unexpected(frets.error());
    }
    const auto fingers = integers(reader, entry, "fingers", path, strings, 0, kHandFingers);
    if (!fingers)
    {
        return std::unexpected(fingers.error());
    }
    const auto openFingers = integers(reader, entry, "openFingers", path, strings, 0, kHandFingers);
    if (!openFingers)
    {
        return std::unexpected(openFingers.error());
    }
    const auto barres = integers(reader, entry, "barres", path, strings, kNoBarre, kFretLimit);
    if (!barres)
    {
        return std::unexpected(barres.error());
    }
    if (const auto error = mutedStringError(*frets, *fingers, *openFingers, *barres))
    {
        return reader.fail(path, *error);
    }

    const auto rootString = reader.requiredInteger(entry, "rootString", path, 0, strings - 1);
    if (!rootString)
    {
        return std::unexpected(rootString.error());
    }
    if ((*frets)[static_cast<std::size_t>(*rootString)] == kMutedString)
    {
        return reader.fail(path + ".rootString", "the root string is muted");
    }
    shape.rootString = *rootString;

    const auto movable = reader.requiredBoolean(entry, "movable", path);
    if (!movable)
    {
        return std::unexpected(movable.error());
    }
    shape.movable = *movable;

    shape.shape = Shape{*frets};
    shape.openFingering = Fingering{.fingers = *openFingers, .barres = barresFrom(*barres, *openFingers, false)};
    shape.movedFingering = Fingering{.fingers = *fingers, .barres = barresFrom(*barres, *fingers, true)};
    return shape;
}

} // namespace

std::expected<ShapeLibrary, LoadError> ShapeLibrary::fromJson(const std::string_view shapesJson,
                                                              const TuningCatalogue& tunings,
                                                              const theory::Catalogue& chords)
{
    const Reader reader("shapes");
    ShapeLibrary library;
    const auto loaded = data::forEachEntry(
        reader, shapesJson, "guitarcomposer.shapes", "shapes",
        [&](const Json& object, const std::string& path) -> std::expected<void, LoadError>
        {
            auto shape = readShape(reader, object, path, tunings, chords);
            if (!shape)
            {
                return std::unexpected(shape.error());
            }

            library.fingerings_.try_emplace(ShapeKey::of(shape->shape, shape->tuning), shape->openFingering);
            if (shape->movable)
            {
                library.fingerings_.try_emplace(ShapeKey::of(shape->shape.movedBy(1), shape->tuning),
                                                shape->movedFingering);
            }
            library.shapes_.push_back(*std::move(shape));
            return {};
        });
    if (!loaded)
    {
        return std::unexpected(loaded.error());
    }
    for (const auto& entry : library.shapes_)
    {
        registerOpenStringExtensions(entry, *chords.quality(entry.quality), library.fingerings_);
    }
    return library;
}

std::expected<ShapeLibrary, LoadError> ShapeLibrary::fromFile(const std::filesystem::path& path,
                                                              const TuningCatalogue& tunings,
                                                              const theory::Catalogue& chords)
{
    const auto text = data::readFile(path);
    if (!text)
    {
        return std::unexpected(text.error());
    }
    return fromJson(*text, tunings, chords);
}

const Fingering* ShapeLibrary::fingeringFor(const ShapeKey& key) const
{
    const auto found = fingerings_.find(key);
    return found == fingerings_.end() ? nullptr : &found->second;
}

} // namespace guitarcomposer::guitar
