// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Chord.h"
#include "engine/theory/Errors.h"

#include <expected>
#include <string>
#include <string_view>

namespace guitarcomposer::theory::detail
{

std::expected<Chord, ParseError> parseHarte(std::string_view text, const NotePrefix& root);
std::string harteSymbol(const Chord& chord);

} // namespace guitarcomposer::theory::detail
