// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/EmbeddedData.h"

#include "BinaryData.h"

#include <string_view>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

EmbeddedData load()
{
    auto catalogue = theory::Catalogue::fromJson(std::string_view(BinaryData::chords_json, BinaryData::chords_jsonSize),
                                                 std::string_view(BinaryData::scales_json, BinaryData::scales_jsonSize))
                         .value();
    auto tunings =
        guitar::TuningCatalogue::fromJson(std::string_view(BinaryData::tunings_json, BinaryData::tunings_jsonSize))
            .value();
    auto shapes = guitar::ShapeLibrary::fromJson(std::string_view(BinaryData::shapes_json, BinaryData::shapes_jsonSize),
                                                 tunings, catalogue)
                      .value();
    auto commonShapes = guitar::CommonShapes::fromJson(
                            std::string_view(BinaryData::commonshapes_json, BinaryData::commonshapes_jsonSize), tunings)
                            .value();
    return EmbeddedData{.catalogue = std::move(catalogue),
                        .tunings = std::move(tunings),
                        .shapes = std::move(shapes),
                        .commonShapes = std::move(commonShapes)};
}

} // namespace

const EmbeddedData& embeddedData()
{
    static const auto kLoaded = load();
    return kLoaded;
}

} // namespace guitarcomposer::plugin
