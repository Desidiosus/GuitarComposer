// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/Catalogue.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <limits>
#include <nlohmann/json.hpp>
#include <set>
#include <sstream>
#include <utility>

namespace guitarcomposer::theory
{
namespace
{

using Json = nlohmann::json;

constexpr int kSupportedVersion = 1;
constexpr const char* kFormatKey = "format";
constexpr const char* kVersionKey = "version";
constexpr const char* kFormulaKey = "formula";

class Reader
{
  public:
    explicit Reader(std::string documentName) : document_(std::move(documentName)) {}

    [[nodiscard]] std::unexpected<LoadError> fail(std::string path, std::string message) const
    {
        return std::unexpected(
            LoadError{.document = document_, .path = std::move(path), .message = std::move(message)});
    }

    std::expected<Json, LoadError> parse(std::string_view text, const std::string_view expectedFormat) const
    {
        Json root;
        try
        {
            root = Json::parse(text);
        }
        catch (const Json::exception& error)
        {
            return fail("$", std::string("invalid JSON: ") + error.what());
        }

        if (!root.is_object())
        {
            return fail("$", "expected a JSON object");
        }
        if (const auto format = requiredString(root, kFormatKey, ""); !format || *format != expectedFormat)
        {
            return fail(kFormatKey, "expected format \"" + std::string(expectedFormat) + "\"");
        }
        const auto version = requiredInteger(root, kVersionKey, "", std::numeric_limits<int>::min(),
                                             std::numeric_limits<int>::max());
        if (!version)
        {
            return std::unexpected(version.error());
        }
        if (*version != kSupportedVersion)
        {
            return fail(kVersionKey, "unsupported version " + std::to_string(*version));
        }
        return root;
    }

    std::expected<const Json*, LoadError> requiredObject(const Json& object, const std::string& key,
                                                         const std::string& parent) const
    {
        if (!object.contains(key) || !object[key].is_object())
        {
            return fail(childPath(parent, key), "missing object");
        }
        return &object[key];
    }

    std::expected<const Json*, LoadError> requiredArray(const Json& object, const std::string& key,
                                                        const std::string& parent) const
    {
        if (!object.contains(key) || !object[key].is_array())
        {
            return fail(childPath(parent, key), "missing array");
        }
        return &object[key];
    }

    std::expected<const Json*, LoadError> objectAt(const Json& array, const std::size_t index,
                                                   const std::string& parent) const
    {
        if (!array[index].is_object())
        {
            return fail(itemPath(parent, index), "expected an object");
        }
        return &array[index];
    }

    std::expected<std::string, LoadError> requiredString(const Json& object, const std::string& key,
                                                         const std::string& parent) const
    {
        if (!object.contains(key) || !object[key].is_string())
        {
            return fail(childPath(parent, key), "missing string");
        }
        return object[key].get<std::string>();
    }

    std::expected<int, LoadError> requiredInteger(const Json& object, const std::string& key,
                                                  const std::string& parent, const int min,
                                                  const int max) const
    {
        if (!object.contains(key))
        {
            return fail(childPath(parent, key), "missing integer");
        }
        return integer(object[key], childPath(parent, key), min, max);
    }

    std::expected<std::vector<std::string>, LoadError> stringList(const Json& object, const std::string& key,
                                                                  const std::string& parent) const
    {
        const auto path = childPath(parent, key);
        std::vector<std::string> result;
        if (!object.contains(key))
        {
            return result;
        }
        if (!object[key].is_array())
        {
            return fail(path, "expected an array of strings");
        }
        for (std::size_t i = 0; i < object[key].size(); ++i)
        {
            if (!object[key][i].is_string())
            {
                return fail(itemPath(path, i), "expected a string");
            }
            result.push_back(object[key][i].get<std::string>());
        }
        return result;
    }

    std::expected<std::vector<Interval>, LoadError> formula(const Json& object,
                                                            const std::string& parent) const
    {
        const auto path = childPath(parent, kFormulaKey);
        if (!object.contains(kFormulaKey) || !object[kFormulaKey].is_array() || object[kFormulaKey].empty())
        {
            return fail(path, "missing formula");
        }

        std::vector<Interval> intervals;
        for (std::size_t i = 0; i < object[kFormulaKey].size(); ++i)
        {
            const auto tokenPath = itemPath(path, i);
            const auto& item = object[kFormulaKey][i];
            if (!item.is_string())
            {
                return fail(tokenPath, "expected a formula token");
            }
            const auto interval = parseInterval(item.get<std::string>());
            if (!interval)
            {
                return fail(tokenPath, "invalid formula token \"" + item.get<std::string>() + "\"");
            }
            if (std::ranges::find(intervals, *interval) != intervals.end())
            {
                return fail(tokenPath, "duplicate formula token");
            }
            intervals.push_back(*interval);
        }

        if (std::ranges::find(intervals, kPerfectUnison) == intervals.end())
        {
            return fail(path, "formula must contain the root \"1\"");
        }

        std::ranges::sort(intervals);
        return intervals;
    }

    std::expected<bool, LoadError> optionalBoolean(const Json& object, const std::string& key,
                                                   const std::string& parent) const
    {
        if (!object.contains(key))
        {
            return false;
        }
        if (!object[key].is_boolean())
        {
            return fail(childPath(parent, key), "must be a boolean");
        }
        return object[key].get<bool>();
    }

    std::expected<int, LoadError> optionalInteger(const Json& object, const std::string& key,
                                                  const std::string& parent, int defaultValue) const
    {
        if (!object.contains(key))
        {
            return defaultValue;
        }
        return integer(object[key], childPath(parent, key), std::numeric_limits<int>::min(),
                       std::numeric_limits<int>::max());
    }

    std::expected<std::string, LoadError> optionalString(const Json& object, const std::string& key,
                                                         const std::string& parent) const
    {
        if (!object.contains(key))
        {
            return std::string();
        }
        if (!object[key].is_string())
        {
            return fail(childPath(parent, key), "must be a string");
        }
        return object[key].get<std::string>();
    }

  private:
    static std::string childPath(const std::string& parent, const std::string& key)
    {
        return parent.empty() ? key : parent + "." + key;
    }

    static std::string itemPath(const std::string& parent, const std::size_t index)
    {
        return parent + "[" + std::to_string(index) + "]";
    }

    std::expected<int, LoadError> integer(const Json& value, const std::string& path, const int min,
                                          const int max) const
    {
        const auto inRange = [&](const auto number)
        { return std::cmp_greater_equal(number, min) && std::cmp_less_equal(number, max); };
        if (!value.is_number_integer() || !(value.is_number_unsigned() ? inRange(value.get<std::uint64_t>())
                                                                       : inRange(value.get<std::int64_t>())))
        {
            return fail(path,
                        "must be an integer from " + std::to_string(min) + " to " + std::to_string(max));
        }
        return value.get<int>();
    }

    std::string document_;
};

bool equalsIgnoringCase(std::string_view a, std::string_view b)
{
    return std::ranges::equal(a, b, [](const unsigned char x, const unsigned char y)
                              { return std::tolower(x) == std::tolower(y); });
}

template <typename Entry, typename ReadEntry>
std::expected<std::vector<Entry>, LoadError>
loadEntries(const Reader& reader, const std::string_view text, const std::string_view format,
            const std::string& arrayKey, const ReadEntry& readEntry)
{
    const auto root = reader.parse(text, format);
    if (!root)
    {
        return std::unexpected(root.error());
    }
    const auto entries = reader.requiredArray(*root, arrayKey, "");
    if (!entries)
    {
        return std::unexpected(entries.error());
    }

    std::vector<Entry> result;
    std::set<std::string> ids;
    for (std::size_t index = 0; index < (*entries)->size(); ++index)
    {
        const auto object = reader.objectAt(**entries, index, arrayKey);
        if (!object)
        {
            return std::unexpected(object.error());
        }
        const auto path = arrayKey + "[" + std::to_string(index) + "]";

        auto id = reader.requiredString(**object, "id", path);
        if (!id)
        {
            return std::unexpected(id.error());
        }
        if (!ids.insert(*id).second)
        {
            return reader.fail(path + ".id", "duplicate id \"" + *id + "\"");
        }

        auto entry = readEntry(reader, **object, path, *std::move(id));
        if (!entry)
        {
            return std::unexpected(entry.error());
        }
        result.push_back(*std::move(entry));
    }
    return result;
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
            return reader.fail(path + ".optional[" + std::to_string(i) + "]", "optional tone not in formula");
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
    const PitchClassSet optionalMask = pitchClassMask(optional);
    return PitchClassSet::fromMask(static_cast<std::uint16_t>(mask.mask() & ~optionalMask.mask())).with(0);
}

std::expected<ChordQuality, LoadError> readQuality(const Reader& reader, const Json& entry,
                                                   const std::string& path, std::string id)
{
    ChordQuality quality;
    quality.id = std::move(id);

    auto formula = reader.formula(entry, path);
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

    auto formula = reader.formula(entry, path);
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

    scale.mask = pitchClassMask(scale.formula);
    scale.brightness = brightnessOf(scale.formula);
    return scale;
}

std::expected<std::vector<ScaleType>, LoadError> loadScales(const std::string_view text)
{
    return loadEntries<ScaleType>(Reader("scales"), text, "guitarcomposer.scales", "scales", readScaleType);
}

std::expected<std::string, LoadError> readFile(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream)
    {
        return std::unexpected(
            LoadError{.document = path.string(), .path = "$", .message = "cannot read file"});
    }
    std::ostringstream contents;
    contents << stream.rdbuf();
    return contents.str();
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

std::expected<Catalogue, LoadError> Catalogue::fromJson(const std::string_view chordsJson,
                                                        const std::string_view scalesJson)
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

std::expected<Catalogue, LoadError> Catalogue::fromDirectory(const std::filesystem::path& directory)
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
