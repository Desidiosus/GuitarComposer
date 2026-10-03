// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Chord.h"
#include "engine/theory/Errors.h"

#include <expected>
#include <string_view>
#include <variant>

namespace guitarcomposer::theory
{

struct NoChord
{
    bool operator==(const NoChord&) const = default;
};

using ParsedChord = std::variant<Chord, NoChord>;

// Error positions are byte offsets into the text.
std::expected<ParsedChord, ParseError> parseChord(std::string_view text);

} // namespace guitarcomposer::theory
