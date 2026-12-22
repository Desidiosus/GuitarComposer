// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"

#include <cstdint>
#include <string>
#include <string_view>

namespace guitarcomposer::plugin
{

/// "Major 2nd" for Dorian: the parent scale's name and the mode's ordinal.
/// "–" when no other catalogue scale shares the parent.
std::string modeLabel(const theory::ScaleType& type, const theory::Catalogue& catalogue);

std::string fitCount(std::int32_t fitting, std::int32_t total);

std::string familyLabel(std::string_view family);

} // namespace guitarcomposer::plugin
