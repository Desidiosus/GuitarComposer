// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>

namespace guitarcomposer::data
{

struct LoadError
{
    std::string document;
    std::string path;
    std::string message;
};

} // namespace guitarcomposer::data
