// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/data/LoadError.h"
#include "engine/guitar/instrument/Tuning.h"

#include <expected>
#include <filesystem>
#include <string_view>
#include <vector>

namespace guitarcomposer::guitar
{

class TuningCatalogue
{
  public:
    static std::expected<TuningCatalogue, data::LoadError> fromJson(std::string_view tuningsJson);
    static std::expected<TuningCatalogue, data::LoadError> fromFile(const std::filesystem::path& path);

    [[nodiscard]] const std::vector<Tuning>& tunings() const { return tunings_; }
    [[nodiscard]] std::vector<Tuning> supportedTunings() const;
    [[nodiscard]] const Tuning* find(std::string_view id) const;

  private:
    TuningCatalogue() = default;

    std::vector<Tuning> tunings_;
};

std::string_view categoryName(TuningCategory category);

} // namespace guitarcomposer::guitar
