// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/EmbeddedData.h"

#include "BinaryData.h"

#include <string_view>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

LoadedData load()
{
    auto catalogue =
        theory::Catalogue::fromJson(std::string_view(BinaryData::chords_json, BinaryData::chords_jsonSize),
                                    std::string_view(BinaryData::scales_json, BinaryData::scales_jsonSize));
    if (!catalogue)
    {
        return std::unexpected(catalogue.error());
    }
    auto tunings = guitar::TuningCatalogue::fromJson(
        std::string_view(BinaryData::tunings_json, BinaryData::tunings_jsonSize));
    if (!tunings)
    {
        return std::unexpected(tunings.error());
    }
    auto shapes = guitar::ShapeLibrary::fromJson(
        std::string_view(BinaryData::shapes_json, BinaryData::shapes_jsonSize), *tunings, *catalogue);
    if (!shapes)
    {
        return std::unexpected(shapes.error());
    }
    return EmbeddedData{
        .catalogue = *std::move(catalogue), .tunings = *std::move(tunings), .shapes = *std::move(shapes)};
}

} // namespace

const LoadedData& embeddedData()
{
    static const auto kLoaded = load();
    return kLoaded;
}

} // namespace guitarcomposer::plugin
