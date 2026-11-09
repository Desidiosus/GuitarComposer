// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/Catalogue.h"

#include "engine/data/JsonReader.h"
#include "engine/text/Search.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace guitarcomposer::theory
{
namespace
{

using data::Entry;
using data::Reader;
using data::readFile;

constexpr auto kFormulaKey = "formula";
constexpr std::int32_t kLowestCommonness = 1;
constexpr std::int32_t kHighestCommonness = 8;

void addDistinct(std::vector<std::string>& values, const std::string& value)
{
    if (!std::ranges::contains(values, value))
    {
        values.push_back(value);
    }
}

template <typename InvalidMessage>
std::vector<Interval> readIntervals(const Entry& entry, const std::string& key, const InvalidMessage& invalidMessage)
{
    const auto tokens = entry.stringList(key);
    std::vector<Interval> intervals;
    for (std::size_t i = 0; i < tokens.size(); ++i)
    {
        const auto interval = parseInterval(tokens[i]);
        if (!interval)
        {
            entry.fail(key, i, invalidMessage(tokens[i]));
        }
        intervals.push_back(*interval);
    }
    return intervals;
}

std::vector<Interval> readFormula(const Entry& entry)
{
    auto intervals = readIntervals(entry, kFormulaKey,
                                   [](const std::string& token) { return "invalid formula token \"" + token + "\""; });
    if (intervals.empty())
    {
        entry.fail(kFormulaKey, "missing formula");
    }

    for (std::size_t i = 1; i < intervals.size(); ++i)
    {
        if (std::ranges::contains(intervals.begin(), intervals.begin() + i, intervals[i]))
        {
            entry.fail(kFormulaKey, i, "duplicate formula token");
        }
    }

    if (!std::ranges::contains(intervals, kPerfectUnison))
    {
        entry.fail(kFormulaKey, "formula must contain the root \"1\"");
    }

    std::ranges::sort(intervals);
    return intervals;
}

std::vector<Interval> readOptionalTones(const Entry& entry, const std::vector<Interval>& formula)
{
    constexpr auto kOptionalKey = "optional";
    constexpr auto kNotInFormula = "optional tone not in formula";
    auto tones = readIntervals(entry, kOptionalKey, [](const std::string&) { return kNotInFormula; });
    for (std::size_t i = 0; i < tones.size(); ++i)
    {
        if (!std::ranges::contains(formula, tones[i]))
        {
            entry.fail(kOptionalKey, i, kNotInFormula);
        }
    }
    return tones;
}

ChordSymbols readSymbols(const Entry& entry)
{
    const auto symbol = entry.object("symbol");
    ChordSymbols symbols;
    symbols.pop = symbol.string("pop");
    symbols.longName = symbol.string("long");
    symbols.jazz = symbol.optionalString("jazz");
    return symbols;
}

PitchClassSet requiredMaskOf(const PitchClassSet mask, const std::vector<Interval>& optional)
{
    return (mask - pitchClassMask(optional)).with(0);
}

ChordQuality readQuality(const Entry& entry, std::string id)
{
    ChordQuality quality;
    quality.id = std::move(id);
    quality.formula = readFormula(entry);
    quality.optional = readOptionalTones(entry, quality.formula);
    quality.symbols = readSymbols(entry);
    quality.aliases = entry.stringList("aliases");
    quality.complexity = entry.integer("complexity", 1, 10);
    quality.minor = entry.optionalBoolean("minor");
    quality.preferred = entry.optionalBoolean("preferred");
    quality.mask = pitchClassMask(quality.formula);
    quality.requiredMask = requiredMaskOf(quality.mask, quality.optional);
    return quality;
}

std::vector<ChordQuality> loadQualities(const data::LoadScope& scope, const std::string_view text)
{
    return Reader(scope, "chords").loadEntries<ChordQuality>(text, "guitarcomposer.chords", "qualities", readQuality);
}

double brightnessOf(const std::vector<Interval>& formula)
{
    double sum = 0.0;
    for (const auto& interval : formula)
    {
        sum += interval.fifths();
    }
    return sum / static_cast<double>(formula.size()) / 3.0;
}

ScaleType readScaleType(const Entry& entry, std::string id)
{
    ScaleType scale;
    scale.id = std::move(id);
    scale.name = entry.string("name");
    scale.formula = readFormula(entry);
    scale.aliases = entry.stringList("aliases");
    scale.tags = entry.stringList("tags");
    scale.family = entry.optionalString("family");
    auto parent = entry.optionalString("parent");
    scale.parent = parent.empty() ? scale.id : std::move(parent);
    scale.mode = entry.optionalInteger("mode", 1);
    scale.description = entry.optionalString("description");
    scale.commonness = entry.integer("commonness", kLowestCommonness, kHighestCommonness);
    scale.mask = pitchClassMask(scale.formula);
    scale.brightness = brightnessOf(scale.formula);
    return scale;
}

std::vector<ScaleType> loadScales(const data::LoadScope& scope, const std::string_view text)
{
    return Reader(scope, "scales").loadEntries<ScaleType>(text, "guitarcomposer.scales", "scales", readScaleType);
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

std::tuple<std::int32_t, bool> ChordQuality::simplicityRank() const
{
    return {complexity, !preferred};
}

LoadedCatalogue Catalogue::fromJson(const std::string_view chordsJson, const std::string_view scalesJson)
{
    return data::load(
        [&](const data::LoadScope& scope)
        {
            Catalogue catalogue;
            catalogue.qualities_ = loadQualities(scope, chordsJson);
            catalogue.scales_ = loadScales(scope, scalesJson);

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
        });
}

LoadedCatalogue Catalogue::fromDirectory(const std::filesystem::path& directory)
{
    return readFile(directory / "chords.json")
        .and_then(
            [&](const std::string& chords)
            {
                return readFile(directory / "scales.json")
                    .and_then([&](const std::string& scales) { return fromJson(chords, scales); });
            });
}

const ChordQuality* Catalogue::quality(const std::string_view id) const
{
    const auto found = std::ranges::find(qualities_, id, &ChordQuality::id);
    return found == qualities_.end() ? nullptr : &*found;
}

const ScaleType* Catalogue::scale(const std::string_view idNameOrAlias) const
{
    const auto matches = [&](const std::string_view candidate)
    { return text::equalsIgnoringCase(candidate, idNameOrAlias); };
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

    std::ranges::stable_sort(matches, [](const ChordQuality* a, const ChordQuality* b) { return ranksBefore(*a, *b); });
    return matches;
}

const ChordQuality* Catalogue::bestQualityWithMask(const PitchClassSet rootRelativeMask) const
{
    return bestByMask_[rootRelativeMask.mask()];
}

} // namespace guitarcomposer::theory
