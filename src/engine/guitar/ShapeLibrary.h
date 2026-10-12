// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Fingering.h"
#include "engine/guitar/Shape.h"
#include "engine/guitar/TuningCatalogue.h"
#include "engine/theory/Catalogue.h"

#include <cstdint>
#include <expected>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace guitarcomposer::guitar
{

enum class Familiarity : std::uint8_t
{
    None,
    Familiar,
    Known
};

using KnownShapes = std::set<ShapeKey>;

struct LibraryShape
{
    std::string quality;
    Tuning tuning;
    Shape shape;
    int rootString = 0;
    bool movable = false;
    Fingering openFingering;
    Fingering movedFingering;
};

class ShapeLibrary
{
  public:
    static std::expected<ShapeLibrary, theory::LoadError>
    fromJson(std::string_view shapesJson, const TuningCatalogue& tunings, const theory::Catalogue& chords);
    static std::expected<ShapeLibrary, theory::LoadError> fromFile(const std::filesystem::path& path,
                                                                   const TuningCatalogue& tunings,
                                                                   const theory::Catalogue& chords);

    [[nodiscard]] const std::vector<LibraryShape>& shapes() const { return shapes_; }
    [[nodiscard]] bool isFamiliar(const ShapeKey& key) const { return fingerings_.contains(key); }
    [[nodiscard]] const Fingering* fingeringFor(const ShapeKey& key) const;

  private:
    ShapeLibrary() = default;

    std::vector<LibraryShape> shapes_;
    std::map<ShapeKey, Fingering> fingerings_;
};

} // namespace guitarcomposer::guitar
