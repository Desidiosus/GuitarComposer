// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/EmbeddedData.h"

#include "BinaryData.h"

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

std::string_view embeddedText(const char* data, const std::int32_t size)
{
    return {data, static_cast<std::size_t>(size)};
}

EmbeddedData load()
{
    auto catalogue = theory::Catalogue::fromJson(embeddedText(BinaryData::chords_json, BinaryData::chords_jsonSize),
                                                 embeddedText(BinaryData::scales_json, BinaryData::scales_jsonSize))
                         .value();
    auto tunings =
        guitar::TuningCatalogue::fromJson(embeddedText(BinaryData::tunings_json, BinaryData::tunings_jsonSize)).value();
    auto shapes = guitar::ShapeLibrary::fromJson(embeddedText(BinaryData::shapes_json, BinaryData::shapes_jsonSize),
                                                 tunings, catalogue)
                      .value();
    auto commonShapes = guitar::CommonShapes::fromJson(
                            embeddedText(BinaryData::commonshapes_json, BinaryData::commonshapes_jsonSize), tunings)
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
