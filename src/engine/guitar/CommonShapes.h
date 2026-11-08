// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/data/LoadError.h"
#include "engine/guitar/instrument/TuningCatalogue.h"
#include "engine/guitar/shapes/Shape.h"
#include "engine/guitar/shapes/ShapeLibrary.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/chords/Chord.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace guitarcomposer::guitar
{

inline constexpr std::size_t kCommonShapeCount = 25;
inline constexpr std::int32_t kCommonShapeHighestFret = 5;
inline constexpr std::array kGeneratedCommonQualities{"maj", "m", "7", "m7", "maj7", "sus2", "sus4"};

struct CommonShape
{
    std::string name;
    theory::Chord chord;
    Shape shape;

    bool operator==(const CommonShape&) const = default;
};

struct CommonShapeList
{
    Tuning tuning;
    std::vector<CommonShape> shapes;

    bool operator==(const CommonShapeList&) const = default;
};

class CommonShapes
{
  public:
    static std::expected<CommonShapes, data::LoadError> fromJson(std::string_view json, const TuningCatalogue& tunings);
    static std::expected<CommonShapes, data::LoadError> fromFile(const std::filesystem::path& path,
                                                                 const TuningCatalogue& tunings);

    [[nodiscard]] const std::vector<CommonShapeList>& lists() const { return lists_; }
    [[nodiscard]] const CommonShapeList& standard() const { return lists_[standardIndex_]; }
    [[nodiscard]] const CommonShapeList* listFor(const Tuning& tuning) const;

  private:
    CommonShapes() = default;

    std::vector<CommonShapeList> lists_;
    std::size_t standardIndex_ = 0;
};

const CommonShapeList* findListFor(std::span<const CommonShapeList> lists, const Tuning& tuning);

theory::Chord commonShapeChord(const CommonShape& shape, const Tuning& listTuning, const Tuning& tuning,
                               std::int32_t capo, const theory::DisplayOptions& options);

CommonShapeList generateCommonShapes(
    const Tuning& tuning, const CommonShapeList& standard, const theory::Catalogue& catalogue,
    const ShapeLibrary& library, const std::function<bool()>& keepGoing = [] { return true; });

} // namespace guitarcomposer::guitar
