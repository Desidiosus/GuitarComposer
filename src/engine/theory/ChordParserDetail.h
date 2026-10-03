// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Chord.h"
#include "engine/theory/Errors.h"

#include <expected>
#include <string_view>

namespace guitarcomposer::theory::detail
{

std::expected<Chord, ParseError> parseQuality(Note root, std::string_view quality);

bool isMajorMarker(std::string_view text);

} // namespace guitarcomposer::theory::detail
