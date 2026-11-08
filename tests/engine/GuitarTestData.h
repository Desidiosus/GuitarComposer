// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "TestHelpers.h"
#include "engine/guitar/CommonShapes.h"
#include "engine/guitar/instrument/TuningCatalogue.h"
#include "engine/guitar/shapes/ShapeGenerator.h"
#include "engine/guitar/shapes/ShapeLibrary.h"
#include "engine/theory/chords/Naming.h"

#include <catch2/catch_tostring.hpp>
#include <cstdint>
#include <optional>
#include <string>

namespace testdata
{

inline const guitarcomposer::guitar::TuningCatalogue& shippedTunings()
{
    static const auto kLoaded =
        guitarcomposer::guitar::TuningCatalogue::fromFile(std::string(GUITARCOMPOSER_GUITAR_DATA_DIR) + "/tunings.json")
            .value();
    return kLoaded;
}

inline const guitarcomposer::guitar::ShapeLibrary& shippedShapes()
{
    static const auto kLoaded =
        guitarcomposer::guitar::ShapeLibrary::fromFile(std::string(GUITARCOMPOSER_GUITAR_DATA_DIR) + "/shapes.json",
                                                       shippedTunings(), shippedCatalogue())
            .value();
    return kLoaded;
}

inline const guitarcomposer::guitar::CommonShapes& shippedCommonShapes()
{
    static const auto kLoaded =
        guitarcomposer::guitar::CommonShapes::fromFile(
            std::string(GUITARCOMPOSER_GUITAR_DATA_DIR) + "/common-shapes.json", shippedTunings())
            .value();
    return kLoaded;
}

inline guitarcomposer::guitar::Tuning tuningNamed(const std::string& id)
{
    const auto* tuning = shippedTunings().find(id);
    REQUIRE(tuning != nullptr);
    return *tuning;
}

inline guitarcomposer::guitar::ShapeSources shippedSources(const guitarcomposer::guitar::KnownShapes* known = nullptr)
{
    return {.catalogue = &shippedCatalogue(), .library = &shippedShapes(), .known = known, .weights = {}};
}

inline std::optional<guitarcomposer::theory::ChordName> notesName(const guitarcomposer::guitar::Shape& shape,
                                                                  const guitarcomposer::guitar::Tuning& tuning,
                                                                  const std::int32_t capo = 0)
{
    return guitarcomposer::theory::nameNotes(guitarcomposer::theory::NoteInput::fromMidi(shape.midiNotes(tuning, capo)),
                                             shippedCatalogue(), {}, {});
}

} // namespace testdata

template <> struct Catch::StringMaker<guitarcomposer::guitar::Shape>
{
    static std::string convert(const guitarcomposer::guitar::Shape& shape)
    {
        return guitarcomposer::guitar::formatShape(shape);
    }
};
