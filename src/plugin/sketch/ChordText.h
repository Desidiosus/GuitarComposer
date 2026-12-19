// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "engine/sketch/Section.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/Errors.h"
#include "engine/theory/chords/Chord.h"
#include "engine/theory/harmony/Roman.h"
#include "engine/theory/scales/Scale.h"
#include "plugin/sketch/ScaleFit.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>

namespace guitarcomposer::plugin
{

inline constexpr std::size_t kShownProblemCharacters = 12;
inline constexpr std::string_view kRestLabel = "N.C.";
inline constexpr std::string_view kTooManyNotesMessage = "This chord has too many notes to play.";

struct SlotText
{
    std::string label;
    theory::NumeralText numeral;
    ScaleFit fit = ScaleFit::Inside;

    bool operator==(const SlotText&) const = default;
};

/// \p shown is the chord sketch::shownChord() gives for \p slot.
std::string slotLabel(const sketch::ChordSlot& slot, const std::optional<theory::Chord>& shown,
                      const theory::Catalogue& catalogue, const theory::DisplayOptions& options);

SlotText slotText(const sketch::ChordSlot& slot, const std::optional<theory::Scale>& scale,
                  const theory::Catalogue& catalogue, const theory::DisplayOptions& options);

struct TypedUnchanged
{
    bool operator==(const TypedUnchanged&) const = default;
};

struct TypedRest
{
    bool operator==(const TypedRest&) const = default;
};

struct TypedName
{
    theory::Chord chord;

    bool operator==(const TypedName&) const = default;
};

struct TypingProblem
{
    std::string message;

    bool operator==(const TypingProblem&) const = default;
};

using TypingOutcome = std::variant<TypedUnchanged, TypedRest, TypedName, TypingProblem>;

TypingOutcome readTyping(std::string_view typed, std::string_view opened, const std::optional<theory::Chord>& shown);
std::string typingProblemMessage(std::string_view typed, const theory::ParseError& error);
std::optional<std::string> typingStartProblem(std::string_view typed);

bool applyTyping(sketch::Section& section, std::size_t index, const std::optional<sketch::SketchChord>& chord,
                 const analysis::Meter& songMeter);

std::string chordNamesText(std::span<const SlotText> texts, std::span<const std::size_t> indices);

std::string lengthLabel(double lengthBeats, double barBeats);

} // namespace guitarcomposer::plugin
