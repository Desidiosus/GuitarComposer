// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/shapes/ShapeLibrary.h"

#include "engine/data/JsonReader.h"
#include "engine/guitar/instrument/Profile.h"
#include "engine/guitar/shapes/PerStringJson.h"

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

using data::Entry;
using data::LoadError;
using data::Reader;

constexpr std::int32_t kNoBarre = -1;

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

void registerFingerings(const LibraryShape& shape, std::map<ShapeKey, Fingering>& fingerings)
{
    fingerings.try_emplace(ShapeKey::of(shape.shape, shape.tuning), shape.openFingering);
    if (shape.movable)
    {
        fingerings.try_emplace(ShapeKey::of(shape.shape.movedBy(1), shape.tuning), shape.movedFingering);
    }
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

const theory::ChordQuality& readQuality(const Entry& entry, const theory::Catalogue& chords)
{
    return *entry.known("quality", [&](const std::string& id) { return chords.quality(id); });
}

LibraryShape readShape(const Entry& entry, const theory::ChordQuality& quality, const TuningCatalogue& tunings)
{
    LibraryShape shape;
    shape.quality = quality.id;
    shape.tuning = *entry.known("tuning", [&](const std::string& id) { return tunings.find(id); });
    const std::int32_t strings = shape.tuning.stringCount();

    const auto frets = perStringIntegers(entry, "frets", strings, kMutedString, kFretLimit);
    const auto fingers = perStringIntegers(entry, "fingers", strings, 0, kHandFingers);
    const auto openFingers = perStringIntegers(entry, "openFingers", strings, 0, kHandFingers);
    const auto barres = perStringIntegers(entry, "barres", strings, kNoBarre, kFretLimit);
    if (const auto error = mutedStringError(frets, fingers, openFingers, barres))
    {
        entry.fail(*error);
    }

    shape.rootString = entry.integer("rootString", 0, strings - 1);
    if (frets[static_cast<std::size_t>(shape.rootString)] == kMutedString)
    {
        entry.fail("rootString", "the root string is muted");
    }
    shape.movable = entry.boolean("movable");

    shape.shape = Shape{frets};
    shape.openFingering = Fingering{.fingers = openFingers, .barres = barresFrom(barres, openFingers, false)};
    shape.movedFingering = Fingering{.fingers = fingers, .barres = barresFrom(barres, fingers, true)};
    return shape;
}

} // namespace

std::expected<ShapeLibrary, LoadError> ShapeLibrary::fromJson(const std::string_view shapesJson,
                                                              const TuningCatalogue& tunings,
                                                              const theory::Catalogue& chords)
{
    return data::load(
        [&]
        {
            ShapeLibrary library;
            std::vector<const theory::ChordQuality*> qualities;
            Reader("shapes").forEachEntry(shapesJson, "guitarcomposer.shapes", "shapes",
                                          [&](const Entry& entry)
                                          {
                                              const auto& quality = readQuality(entry, chords);
                                              library.shapes_.push_back(readShape(entry, quality, tunings));
                                              qualities.push_back(&quality);
                                              registerFingerings(library.shapes_.back(), library.fingerings_);
                                          });
            for (const auto& [shape, quality] : std::views::zip(library.shapes_, qualities))
            {
                registerOpenStringExtensions(shape, *quality, library.fingerings_);
            }
            return library;
        });
}

std::expected<ShapeLibrary, LoadError> ShapeLibrary::fromFile(const std::filesystem::path& path,
                                                              const TuningCatalogue& tunings,
                                                              const theory::Catalogue& chords)
{
    return data::readFile(path).and_then([&](const std::string& text) { return fromJson(text, tunings, chords); });
}

const Fingering* ShapeLibrary::fingeringFor(const ShapeKey& key) const
{
    const auto found = fingerings_.find(key);
    return found == fingerings_.end() ? nullptr : &found->second;
}

} // namespace guitarcomposer::guitar
