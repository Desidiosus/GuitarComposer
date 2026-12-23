// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Voicing.h"
#include "plugin/midi/ScaleRun.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace guitarcomposer::plugin
{

inline constexpr auto kNoShape = "No guitar shape, played as a block chord";

inline std::string noShapeLine(const std::string_view indent, const std::vector<std::string>& names,
                               const std::vector<std::size_t>& unvoiced)
{
    if (unvoiced.empty())
    {
        return {};
    }
    std::string line = std::string(indent) + kNoShape + ":";
    for (const auto index : unvoiced)
    {
        line += " " + names[index];
    }
    return line + "\n";
}

} // namespace guitarcomposer::plugin
