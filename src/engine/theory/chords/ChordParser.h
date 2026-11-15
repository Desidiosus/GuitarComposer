// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Errors.h"
#include "engine/theory/chords/Chord.h"

#include <expected>
#include <optional>
#include <string_view>
#include <variant>
#include <vector>

namespace guitarcomposer::theory
{

struct NoChord
{
    bool operator==(const NoChord&) const = default;
};

using ParsedChord = std::variant<Chord, NoChord>;

/// Error positions are byte offsets into the text.
std::expected<ParsedChord, ParseError> parseChord(std::string_view text);
/// A no-chord symbol gives nothing.
std::optional<Chord> parsePlayableChord(std::string_view text);
/// Reads space-separated chord symbols. A no-chord symbol is an error.
std::expected<std::vector<Chord>, ParseError> parseChordSequence(std::string_view text);

} // namespace guitarcomposer::theory
