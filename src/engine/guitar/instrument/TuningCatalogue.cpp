// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/instrument/TuningCatalogue.h"

#include "engine/data/JsonReader.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <optional>
#include <utility>

namespace guitarcomposer::guitar
{
namespace
{

using data::Json;
using data::LoadError;
using data::Reader;

constexpr std::array<std::pair<TuningCategory, std::string_view>, 9> kCategoryNames{{
    {TuningCategory::Standard, "standard"},
    {TuningCategory::Open, "open"},
    {TuningCategory::Drop, "drop"},
    {TuningCategory::Regular, "regular"},
    {TuningCategory::Bass, "bass"},
    {TuningCategory::Baritone, "baritone"},
    {TuningCategory::Extended, "extended"},
    {TuningCategory::Other, "other"},
    {TuningCategory::Custom, "custom"},
}};

std::optional<TuningCategory> storedCategory(const std::string_view name)
{
    for (const auto& [category, categoryText] : kCategoryNames)
    {
        if (categoryText == name && category != TuningCategory::Custom)
        {
            return category;
        }
    }
    return std::nullopt;
}

std::expected<Tuning, LoadError> readTuning(const Reader& reader, const Json& entry, const std::string& path,
                                            std::string id)
{
    Tuning tuning;
    tuning.id = std::move(id);

    auto name = reader.requiredString(entry, "name", path);
    if (!name)
    {
        return std::unexpected(name.error());
    }
    tuning.name = std::move(*name);

    const auto categoryText = reader.requiredString(entry, "category", path);
    if (!categoryText)
    {
        return std::unexpected(categoryText.error());
    }
    const auto category = storedCategory(*categoryText);
    if (!category)
    {
        return reader.fail(path + ".category", "unknown category \"" + *categoryText + "\"");
    }
    tuning.category = *category;

    const auto strings = reader.stringList(entry, "strings", path);
    if (!strings)
    {
        return std::unexpected(strings.error());
    }
    if (std::cmp_less(strings->size(), kMinStrings) || std::cmp_greater(strings->size(), kMaxStrings))
    {
        return reader.fail(path + ".strings", stringCountError());
    }
    for (std::size_t index = 0; index < strings->size(); ++index)
    {
        const auto pitch = theory::parsePitch((*strings)[index]);
        if (!pitch)
        {
            return reader.fail(Reader::itemPath(path + ".strings", index),
                               "invalid pitch \"" + (*strings)[index] + "\": " + pitch.error().message);
        }
        tuning.strings.push_back(*pitch);
    }
    return tuning;
}

} // namespace

std::expected<TuningCatalogue, LoadError> TuningCatalogue::fromJson(const std::string_view tuningsJson)
{
    auto tunings =
        data::loadEntries<Tuning>(Reader("tunings"), tuningsJson, "guitarcomposer.tunings", "tunings", readTuning);
    if (!tunings)
    {
        return std::unexpected(tunings.error());
    }
    TuningCatalogue catalogue;
    catalogue.tunings_ = std::move(*tunings);
    return catalogue;
}

std::expected<TuningCatalogue, LoadError> TuningCatalogue::fromFile(const std::filesystem::path& path)
{
    const auto text = data::readFile(path);
    if (!text)
    {
        return std::unexpected(text.error());
    }
    return fromJson(*text);
}

std::vector<Tuning> TuningCatalogue::supportedTunings() const
{
    std::vector<Tuning> supported;
    std::ranges::copy_if(tunings_, std::back_inserter(supported), isSupportedTuning);
    return supported;
}

const Tuning* TuningCatalogue::find(const std::string_view id) const
{
    const auto found = std::ranges::find(tunings_, id, &Tuning::id);
    return found == tunings_.end() ? nullptr : &*found;
}

std::string_view categoryName(const TuningCategory category)
{
    for (const auto& [candidate, name] : kCategoryNames)
    {
        if (candidate == category)
        {
            return name;
        }
    }
    return "other";
}

} // namespace guitarcomposer::guitar
