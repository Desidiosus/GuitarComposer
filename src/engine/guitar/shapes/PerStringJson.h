// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/data/JsonReader.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace guitarcomposer::guitar
{

inline std::vector<std::int32_t> perStringIntegers(const data::Entry& entry, const std::string& key,
                                                   const std::int32_t strings, const std::int32_t min,
                                                   const std::int32_t max)
{
    auto values = entry.integerList(key, min, max);
    if (std::cmp_not_equal(values.size(), strings))
    {
        entry.fail(key, "expected one value per string (" + std::to_string(strings) + ")");
    }
    return values;
}

} // namespace guitarcomposer::guitar
