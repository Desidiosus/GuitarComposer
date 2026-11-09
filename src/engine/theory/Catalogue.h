// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/data/LoadError.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/pitch/Interval.h"
#include "engine/theory/pitch/PitchClassSet.h"

#include <cstdint>
#include <expected>
#include <filesystem>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace guitarcomposer::theory
{

struct ChordSymbols
{
    std::string pop;
    std::string jazz;
    std::string longName;
};

struct ChordQuality
{
    std::string id;
    std::vector<Interval> formula;
    std::vector<Interval> optional;
    ChordSymbols symbols;
    std::vector<std::string> aliases;
    std::int32_t complexity = 1;
    bool minor = false;
    bool preferred = false;
    PitchClassSet mask;
    PitchClassSet requiredMask;

    [[nodiscard]] const std::string& symbol(SymbolStyle style) const;
    [[nodiscard]] bool fits(PitchClassSet rootRelative) const;
    [[nodiscard]] std::tuple<std::int32_t, bool> simplicityRank() const;
};

struct ScaleType
{
    std::string id;
    std::string name;
    std::vector<std::string> aliases;
    std::string family;
    std::string parent;
    std::int32_t mode = 1;
    std::int32_t commonness = 0;
    std::vector<Interval> formula;
    std::vector<std::string> tags;
    std::string description;
    PitchClassSet mask;
    double brightness = 0.0;
};

class Catalogue;
using LoadedCatalogue = std::expected<Catalogue, data::LoadError>;

class Catalogue
{
  public:
    static LoadedCatalogue fromJson(std::string_view chordsJson, std::string_view scalesJson);
    static LoadedCatalogue fromDirectory(const std::filesystem::path& directory);

    Catalogue(Catalogue&&) noexcept = default;
    Catalogue& operator=(Catalogue&&) noexcept = default;
    Catalogue(const Catalogue&) = delete;
    Catalogue& operator=(const Catalogue&) = delete;

    [[nodiscard]] const std::vector<ChordQuality>& qualities() const { return qualities_; }
    [[nodiscard]] const std::vector<ScaleType>& scales() const { return scales_; }

    [[nodiscard]] const ChordQuality* quality(std::string_view id) const;
    [[nodiscard]] const ScaleType* scale(std::string_view idNameOrAlias) const;
    [[nodiscard]] std::vector<std::string> scaleFamilies() const;
    [[nodiscard]] std::vector<std::string> moodTags() const;
    [[nodiscard]] std::vector<const ChordQuality*> qualitiesWithMask(PitchClassSet rootRelativeMask) const;
    [[nodiscard]] const ChordQuality* bestQualityWithMask(PitchClassSet rootRelativeMask) const;

  private:
    Catalogue() = default;

    std::vector<ChordQuality> qualities_;
    std::vector<ScaleType> scales_;
    std::vector<const ChordQuality*> bestByMask_;
};

} // namespace guitarcomposer::theory
