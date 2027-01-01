// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/shapes/ShapeGenerator.h"
#include "engine/progression/Chord.h"
#include "engine/progression/SectionEdit.h"
#include "engine/session/Section.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/Errors.h"
#include "engine/theory/chords/Chord.h"
#include "engine/theory/harmony/Roman.h"
#include "engine/theory/scales/Scale.h"
#include "plugin/chords/ScaleFit.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>

namespace guitarcomposer::plugin
{

inline constexpr std::size_t kMaxQuotedCharacters = 12;
inline constexpr std::string_view kRestLabel = "N.C.";

struct SlotText
{
    std::string label;
    theory::NumeralText numeral;
    ScaleFit fit = ScaleFit::Inside;

    bool operator==(const SlotText&) const = default;
};

std::string slotLabel(const progression::ChordSlot& slot, const std::optional<theory::Chord>& displayedName,
                      const theory::Catalogue& catalogue, const theory::DisplayOptions& options);

SlotText slotText(const progression::ChordSlot& slot, const std::optional<theory::Scale>& scale,
                  const theory::Catalogue& catalogue, const theory::DisplayOptions& options);

struct TypedUnchanged
{
    bool operator==(const TypedUnchanged&) const = default;
};

struct TypedRest
{
    bool operator==(const TypedRest&) const = default;
};

struct TypingProblem
{
    std::string message;

    bool operator==(const TypingProblem&) const = default;
};

using TypingOutcome = std::variant<TypedUnchanged, TypedRest, progression::Chord, TypingProblem>;

TypingOutcome readTyping(std::string_view typed, std::string_view opened,
                         const std::optional<progression::Chord>& replacedChord,
                         const std::optional<theory::Scale>& scale, const theory::Catalogue& catalogue,
                         const theory::DisplayOptions& options, const guitar::VoicingSetup& setup);
std::string typingProblemMessage(std::string_view typed, const theory::ParseError& error);
std::optional<std::string> typingStartProblem(std::string_view typed);

progression::SectionEdit editFromTyping(const session::Section& section, std::size_t index,
                                        std::optional<progression::Chord> chord);

std::string chordNamesText(std::span<const SlotText> texts, std::span<const std::size_t> indices);

std::string lengthLabel(double lengthBeats, double barBeats);

} // namespace guitarcomposer::plugin
