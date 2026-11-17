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

inline constexpr auto kNoPosition = "No guitar shape, played as a block chord";

inline std::string noPositionLine(const std::string_view indent, const std::vector<std::string>& names,
                                  const std::vector<std::size_t>& unplaced)
{
    if (unplaced.empty())
    {
        return {};
    }
    std::string line = std::string(indent) + kNoPosition + ":";
    for (const auto index : unplaced)
    {
        line += " " + names[index];
    }
    return line + "\n";
}

} // namespace guitarcomposer::plugin
