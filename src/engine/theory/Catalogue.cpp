// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/Catalogue.h"

#include "engine/data/JsonReader.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <utility>

namespace guitarcomposer::theory
{
namespace
{

using data::Json;
using data::loadEntries;
using data::LoadError;
using data::Reader;
using data::readFile;

constexpr auto kFormulaKey = "formula";
constexpr int kLowestCommonness = 1;
constexpr int kHighestCommonness = 8;

bool equalsIgnoringCase(std::string_view a, std::string_view b)
{
    return std::ranges::equal(a, b, [](const unsigned char x, const unsigned char y)
                              { return std::tolower(x) == std::tolower(y); });
}

void addDistinct(std::vector<std::string>& values, const std::string& value)
{
    if (!std::ranges::contains(values, value))
    {
        values.push_back(value);
    }
}

std::expected<std::vector<Interval>, LoadError> readFormula(const Reader& reader, const Json& object,
                                                            const std::string& parent)
{
    const auto path = Reader::childPath(parent, kFormulaKey);
    if (!object.contains(kFormulaKey) || !object[kFormulaKey].is_array() || object[kFormulaKey].empty())
    {
        return reader.fail(path, "missing formula");
    }

    std::vector<Interval> intervals;
    for (std::size_t i = 0; i < object[kFormulaKey].size(); ++i)
    {
        const auto tokenPath = Reader::itemPath(path, i);
        const auto& item = object[kFormulaKey][i];
        if (!item.is_string())
        {
            return reader.fail(tokenPath, "expected a formula token");
        }
        const auto interval = parseInterval(item.get<std::string>());
        if (!interval)
        {
            return reader.fail(tokenPath, "invalid formula token \"" + item.get<std::string>() + "\"");
        }
        if (std::ranges::find(intervals, *interval) != intervals.end())
        {
            return reader.fail(tokenPath, "duplicate formula token");
        }
        intervals.push_back(*interval);
    }

    if (std::ranges::find(intervals, kPerfectUnison) == intervals.end())
    {
        return reader.fail(path, "formula must contain the root \"1\"");
    }

    std::ranges::sort(intervals);
    return intervals;
}

std::expected<std::vector<Interval>, LoadError> readOptionalTones(const Reader& reader, const Json& entry,
                                                                  const std::string& path,
                                                                  const std::vector<Interval>& formula)
{
    const auto optional = reader.stringList(entry, "optional", path);
    if (!optional)
    {
        return std::unexpected(optional.error());
    }

    std::vector<Interval> tones;
    for (std::size_t i = 0; i < optional->size(); ++i)
    {
        const auto interval = parseInterval((*optional)[i]);
        if (!interval || std::ranges::find(formula, *interval) == formula.end())
        {
            return reader.fail(Reader::itemPath(path + ".optional", i), "optional tone not in formula");
        }
        tones.push_back(*interval);
    }
    return tones;
}

std::expected<ChordSymbols, LoadError> readSymbols(const Reader& reader, const Json& entry,
                                                   const std::string& path)
{
    const auto symbolObject = reader.requiredObject(entry, "symbol", path);
    if (!symbolObject)
    {
        return std::unexpected(symbolObject.error());
    }
    const auto& symbol = **symbolObject;
    const auto symbolPath = path + ".symbol";

    ChordSymbols symbols;
    auto pop = reader.requiredString(symbol, "pop", symbolPath);
    if (!pop)
    {
        return std::unexpected(pop.error());
    }
    symbols.pop = std::move(*pop);

    auto longName = reader.requiredString(symbol, "long", symbolPath);
    if (!longName)
    {
        return std::unexpected(longName.error());
    }
    symbols.longName = std::move(*longName);

    auto jazz = reader.optionalString(symbol, "jazz", symbolPath);
    if (!jazz)
    {
        return std::unexpected(jazz.error());
    }
    symbols.jazz = std::move(*jazz);
    return symbols;
}

PitchClassSet requiredMaskOf(const PitchClassSet mask, const std::vector<Interval>& optional)
{
    return (mask - pitchClassMask(optional)).with(0);
}

std::expected<ChordQuality, LoadError> readQuality(const Reader& reader, const Json& entry,
                                                   const std::string& path, std::string id)
{
    ChordQuality quality;
    quality.id = std::move(id);

    auto formula = readFormula(reader, entry, path);
    if (!formula)
    {
        return std::unexpected(formula.error());
    }
    quality.formula = std::move(*formula);

    auto optional = readOptionalTones(reader, entry, path, quality.formula);
    if (!optional)
    {
        return std::unexpected(optional.error());
    }
    quality.optional = std::move(*optional);

    auto symbols = readSymbols(reader, entry, path);
    if (!symbols)
    {
        return std::unexpected(symbols.error());
    }
    quality.symbols = std::move(*symbols);

    auto aliases = reader.stringList(entry, "aliases", path);
    if (!aliases)
    {
        return std::unexpected(aliases.error());
    }
    quality.aliases = std::move(*aliases);

    const auto complexity = reader.requiredInteger(entry, "complexity", path, 1, 10);
    if (!complexity)
    {
        return std::unexpected(complexity.error());
    }
    quality.complexity = *complexity;

    const auto minor = reader.optionalBoolean(entry, "minor", path);
    if (!minor)
    {
        return std::unexpected(minor.error());
    }
    quality.minor = *minor;

    const auto preferred = reader.optionalBoolean(entry, "preferred", path);
    if (!preferred)
    {
        return std::unexpected(preferred.error());
    }
    quality.preferred = *preferred;

    quality.mask = pitchClassMask(quality.formula);
    quality.requiredMask = requiredMaskOf(quality.mask, quality.optional);
    return quality;
}

std::expected<std::vector<ChordQuality>, LoadError> loadQualities(const std::string_view text)
{
    return loadEntries<ChordQuality>(Reader("chords"), text, "guitarcomposer.chords", "qualities",
                                     readQuality);
}

double brightnessOf(const std::vector<Interval>& formula)
{
    if (formula.empty())
    {
        return 0.0;
    }
    double sum = 0.0;
    for (const auto& interval : formula)
    {
        sum += interval.fifths();
    }
    return sum / static_cast<double>(formula.size()) / 3.0;
}

std::expected<ScaleType, LoadError> readScaleType(const Reader& reader, const Json& entry,
                                                  const std::string& path, std::string id)
{
    ScaleType scale;
    scale.id = std::move(id);

    auto name = reader.requiredString(entry, "name", path);
    if (!name)
    {
        return std::unexpected(name.error());
    }
    scale.name = std::move(*name);

    auto formula = readFormula(reader, entry, path);
    if (!formula)
    {
        return std::unexpected(formula.error());
    }
    scale.formula = std::move(*formula);

    auto aliases = reader.stringList(entry, "aliases", path);
    if (!aliases)
    {
        return std::unexpected(aliases.error());
    }
    scale.aliases = std::move(*aliases);

    auto tags = reader.stringList(entry, "tags", path);
    if (!tags)
    {
        return std::unexpected(tags.error());
    }
    scale.tags = std::move(*tags);

    auto family = reader.optionalString(entry, "family", path);
    if (!family)
    {
        return std::unexpected(family.error());
    }
    scale.family = std::move(*family);

    auto parent = reader.optionalString(entry, "parent", path);
    if (!parent)
    {
        return std::unexpected(parent.error());
    }
    scale.parent = parent->empty() ? scale.id : std::move(*parent);

    const auto mode = reader.optionalInteger(entry, "mode", path, 1);
    if (!mode)
    {
        return std::unexpected(mode.error());
    }
    scale.mode = *mode;

    auto description = reader.optionalString(entry, "description", path);
    if (!description)
    {
        return std::unexpected(description.error());
    }
    scale.description = std::move(*description);

    const auto commonness =
        reader.requiredInteger(entry, "commonness", path, kLowestCommonness, kHighestCommonness);
    if (!commonness)
    {
        return std::unexpected(commonness.error());
    }
    scale.commonness = *commonness;

    scale.mask = pitchClassMask(scale.formula);
    scale.brightness = brightnessOf(scale.formula);
    return scale;
}

std::expected<std::vector<ScaleType>, LoadError> loadScales(const std::string_view text)
{
    return loadEntries<ScaleType>(Reader("scales"), text, "guitarcomposer.scales", "scales", readScaleType);
}

bool ranksBefore(const ChordQuality& a, const ChordQuality& b)
{
    if (a.preferred != b.preferred)
    {
        return a.preferred;
    }
    return a.complexity < b.complexity;
}

} // namespace

const std::string& ChordQuality::symbol(const SymbolStyle style) const
{
    switch (style)
    {
    case SymbolStyle::Jazz:
        return symbols.jazz.empty() ? symbols.pop : symbols.jazz;
    case SymbolStyle::Long:
        return symbols.longName;
    case SymbolStyle::Pop:
    case SymbolStyle::Harte:
        break;
    }
    return symbols.pop;
}

bool ChordQuality::fits(const PitchClassSet rootRelative) const
{
    return requiredMask.isSubsetOf(rootRelative) && rootRelative.isSubsetOf(mask);
}

LoadedCatalogue Catalogue::fromJson(const std::string_view chordsJson, const std::string_view scalesJson)
{
    auto qualities = loadQualities(chordsJson);
    if (!qualities)
    {
        return std::unexpected(qualities.error());
    }
    auto scales = loadScales(scalesJson);
    if (!scales)
    {
        return std::unexpected(scales.error());
    }

    Catalogue catalogue;
    catalogue.qualities_ = std::move(*qualities);
    catalogue.scales_ = std::move(*scales);

    catalogue.bestByMask_.assign(kPitchClassSetCount, nullptr);
    for (const auto& quality : catalogue.qualities_)
    {
        if (auto& best = catalogue.bestByMask_[quality.mask.mask()];
            best == nullptr || ranksBefore(quality, *best))
        {
            best = &quality;
        }
    }
    return catalogue;
}

LoadedCatalogue Catalogue::fromDirectory(const std::filesystem::path& directory)
{
    const auto chords = readFile(directory / "chords.json");
    if (!chords)
    {
        return std::unexpected(chords.error());
    }
    const auto scales = readFile(directory / "scales.json");
    if (!scales)
    {
        return std::unexpected(scales.error());
    }
    return fromJson(*chords, *scales);
}

const ChordQuality* Catalogue::quality(const std::string_view id) const
{
    const auto found = std::ranges::find(qualities_, id, &ChordQuality::id);
    return found == qualities_.end() ? nullptr : &*found;
}

const ScaleType* Catalogue::scale(const std::string_view idNameOrAlias) const
{
    const auto matches = [&](const std::string_view candidate)
    { return equalsIgnoringCase(candidate, idNameOrAlias); };
    const auto found = std::ranges::find_if(
        scales_, [&](const ScaleType& scale)
        { return matches(scale.id) || matches(scale.name) || std::ranges::any_of(scale.aliases, matches); });
    return found == scales_.end() ? nullptr : &*found;
}

std::vector<std::string> Catalogue::scaleFamilies() const
{
    std::vector<std::string> families;
    for (const auto& scale : scales_)
    {
        addDistinct(families, scale.family);
    }
    return families;
}

std::vector<std::string> Catalogue::moodTags() const
{
    std::vector<std::string> tags;
    for (const auto& scale : scales_)
    {
        for (const auto& tag : scale.tags)
        {
            addDistinct(tags, tag);
        }
    }
    return tags;
}

std::vector<const ChordQuality*> Catalogue::qualitiesWithMask(const PitchClassSet rootRelativeMask) const
{
    std::vector<const ChordQuality*> matches;
    for (const auto& quality : qualities_)
    {
        if (quality.mask == rootRelativeMask)
        {
            matches.push_back(&quality);
        }
    }

    std::ranges::stable_sort(matches, [](const ChordQuality* a, const ChordQuality* b)
                             { return ranksBefore(*a, *b); });
    return matches;
}

const ChordQuality* Catalogue::bestQualityWithMask(const PitchClassSet rootRelativeMask) const
{
    return bestByMask_[rootRelativeMask.mask()];
}

} // namespace guitarcomposer::theory
