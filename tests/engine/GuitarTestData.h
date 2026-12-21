// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "TestHelpers.h"
#include "engine/guitar/ChordLibrary.h"
#include "engine/guitar/CommonShapes.h"
#include "engine/guitar/instrument/TuningCatalogue.h"
#include "engine/guitar/shapes/ShapeGenerator.h"
#include "engine/guitar/shapes/ShapeLibrary.h"
#include "engine/progression/Chord.h"
#include "engine/theory/chords/Naming.h"

#include <catch2/catch_tostring.hpp>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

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

inline guitarcomposer::guitar::VoicingSetup shippedSetup()
{
    guitarcomposer::guitar::VoicingSetup setup;
    setup.library = &shippedShapes();
    setup.commonShapes = &shippedCommonShapes();
    return setup;
}

inline std::string shapeTextOf(const guitarcomposer::progression::Chord& chord)
{
    REQUIRE(chord.shape.has_value());
    return guitarcomposer::guitar::formatShape(*chord.shape);
}

inline std::optional<guitarcomposer::theory::ChordName> notesName(const guitarcomposer::guitar::Shape& shape,
                                                                  const guitarcomposer::guitar::Tuning& tuning,
                                                                  const std::int32_t capo = 0)
{
    return guitarcomposer::theory::nameNotes(guitarcomposer::theory::NoteInput::fromMidi(shape.midiNotes(tuning, capo)),
                                             shippedCatalogue(), {}, {});
}

inline guitarcomposer::guitar::LibraryContext libraryContext(const guitarcomposer::guitar::Profile& profile = {})
{
    guitarcomposer::guitar::LibraryContext context;
    context.catalogue = &shippedCatalogue();
    context.library = &shippedShapes();
    context.profile = profile;
    return context;
}

inline std::vector<guitarcomposer::guitar::LibraryEntry>
standardEntries(const guitarcomposer::guitar::LibraryContext& context)
{
    return guitarcomposer::guitar::libraryEntries(context, shippedCommonShapes().standard());
}

inline const std::vector<guitarcomposer::guitar::LibraryEntry>& defaultEntries()
{
    static const auto kEntries = standardEntries(libraryContext());
    return kEntries;
}

inline std::string shapesJson(const std::string& entries)
{
    return R"({"format": "guitarcomposer.shapes", "version": 1, "shapes": [)" + entries + "]}";
}

inline guitarcomposer::guitar::ShapeLibrary libraryFrom(const std::string& entries)
{
    auto loaded =
        guitarcomposer::guitar::ShapeLibrary::fromJson(shapesJson(entries), shippedTunings(), shippedCatalogue());
    REQUIRE(loaded.has_value());
    return std::move(*loaded);
}

inline guitarcomposer::guitar::ShapeId standardId(const guitarcomposer::guitar::Shape& shape)
{
    return guitarcomposer::guitar::ShapeId::of(shape, guitarcomposer::guitar::standardTuning());
}

struct ShapeFields
{
    std::string quality = R"("maj")";
    std::string tuning = R"("standard")";
    std::string frets = "[0, 2, 2, 1, 0, 0]";
    std::string fingers = "[1, 3, 4, 2, 1, 1]";
    std::string openFingers = "[0, 2, 3, 1, 0, 0]";
    std::string barres = "[0, 0, 0, 0, 0, 0]";
    std::string rootString = "0";
};

inline std::string shapeEntry(const ShapeFields& fields)
{
    return R"({"quality": )" + fields.quality + R"(, "tuning": )" + fields.tuning + R"(, "frets": )" + fields.frets +
           R"(, "fingers": )" + fields.fingers + R"(, "openFingers": )" + fields.openFingers + R"(, "barres": )" +
           fields.barres + R"(, "rootString": )" + fields.rootString + R"(, "movable": true})";
}

} // namespace testdata

template <> struct Catch::StringMaker<guitarcomposer::guitar::Shape>
{
    static std::string convert(const guitarcomposer::guitar::Shape& shape)
    {
        return guitarcomposer::guitar::formatShape(shape);
    }
};
