// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/data/JsonReader.h"

#include <cstdint>
#include <expected>
#include <string>
#include <utility>
#include <vector>

namespace guitarcomposer::guitar
{

inline std::expected<std::vector<std::int32_t>, data::LoadError>
perStringIntegers(const data::Reader& reader, const data::Json& entry, const std::string& key, const std::string& path,
                  const std::int32_t strings, const std::int32_t min, const std::int32_t max)
{
    auto values = reader.integerList(entry, key, path, min, max);
    if (values && std::cmp_not_equal(values->size(), strings))
    {
        return reader.fail(data::Reader::childPath(path, key),
                           "expected one value per string (" + std::to_string(strings) + ")");
    }
    return values;
}

} // namespace guitarcomposer::guitar
