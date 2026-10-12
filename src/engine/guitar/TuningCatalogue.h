// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Tuning.h"
#include "engine/theory/Catalogue.h"

#include <expected>
#include <filesystem>
#include <string_view>
#include <vector>

namespace guitarcomposer::guitar
{

class TuningCatalogue
{
  public:
    static std::expected<TuningCatalogue, theory::LoadError> fromJson(std::string_view tuningsJson);
    static std::expected<TuningCatalogue, theory::LoadError> fromFile(const std::filesystem::path& path);

    [[nodiscard]] const std::vector<Tuning>& tunings() const { return tunings_; }
    [[nodiscard]] const Tuning* find(std::string_view id) const;

  private:
    TuningCatalogue() = default;

    std::vector<Tuning> tunings_;
};

std::string_view categoryName(TuningCategory category);

} // namespace guitarcomposer::guitar
