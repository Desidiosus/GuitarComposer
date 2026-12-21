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

using data::Entry;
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

Tuning readTuning(const Entry& entry, std::string id)
{
    Tuning tuning;
    tuning.id = std::move(id);
    tuning.name = entry.string("name");
    tuning.category = *entry.lookUp("category", storedCategory);

    const auto strings = entry.stringList("strings");
    if (!isValidStringCount(strings.size()))
    {
        entry.fail("strings", stringCountError());
    }
    for (std::size_t index = 0; index < strings.size(); ++index)
    {
        const auto pitch = theory::parsePitch(strings[index]);
        if (!pitch)
        {
            entry.fail("strings", index, "invalid pitch \"" + strings[index] + "\": " + pitch.error().message);
        }
        tuning.strings.push_back(*pitch);
    }
    return tuning;
}

} // namespace

std::expected<TuningCatalogue, LoadError> TuningCatalogue::fromJson(const std::string_view tuningsJson)
{
    return data::load(
        [&](const data::LoadScope& scope)
        {
            TuningCatalogue catalogue;
            catalogue.tunings_ = Reader(scope, "tunings")
                                     .loadEntries<Tuning>(tuningsJson, "guitarcomposer.tunings", "tunings", readTuning);
            return catalogue;
        });
}

std::expected<TuningCatalogue, LoadError> TuningCatalogue::fromFile(const std::filesystem::path& path)
{
    return data::readFile(path).and_then([&](const std::string& text) { return fromJson(text); });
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
