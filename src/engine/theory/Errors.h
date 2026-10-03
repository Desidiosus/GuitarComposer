// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <string>

namespace guitarcomposer::theory
{

struct ParseError
{
    std::size_t position = 0;
    std::string token;
    std::string message;

    bool operator==(const ParseError&) const = default;
};

} // namespace guitarcomposer::theory
