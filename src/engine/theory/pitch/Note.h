// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Errors.h"
#include "engine/theory/pitch/PitchClassSet.h"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>

namespace guitarcomposer::theory
{

enum class Letter : std::uint8_t
{
    C,
    D,
    E,
    F,
    G,
    A,
    B
};

enum class Accidentals : std::uint8_t
{
    Ascii,
    Unicode
};

inline constexpr std::string_view kAsciiSharp = "#";
inline constexpr std::string_view kAsciiFlat = "b";
inline constexpr std::string_view kAsciiDoubleSharp = "##";
inline constexpr std::string_view kAsciiDoubleFlat = "bb";
inline constexpr std::string_view kUnicodeSharp = "♯";
inline constexpr std::string_view kUnicodeFlat = "♭";
inline constexpr std::string_view kUnicodeNatural = "♮";
inline constexpr std::string_view kUnicodeDoubleSharp = "𝄪";
inline constexpr std::string_view kUnicodeDoubleFlat = "𝄫";

std::int32_t letterIndex(Letter letter);
std::int32_t naturalPitchClass(Letter letter);
Letter letterFromIndex(std::int32_t index);

class Note
{
  public:
    constexpr Note() = default;
    constexpr Note(const Letter letter, const std::int32_t alteration) : letter_(letter), alteration_(alteration) {}

    static Note fromFifths(std::int32_t fifths);

    [[nodiscard]] Letter letter() const { return letter_; }
    [[nodiscard]] std::int32_t alteration() const { return alteration_; }
    [[nodiscard]] std::int32_t pitchClass() const;
    [[nodiscard]] std::int32_t fifths() const;

    bool operator==(const Note&) const = default;

  private:
    Letter letter_ = Letter::C;
    std::int32_t alteration_ = 0;
};

bool hasDoubleAccidental(Note note);

namespace helpers
{

struct AccidentalPrefix
{
    std::int32_t alteration = 0;
    std::size_t length = 0;
};

AccidentalPrefix parseAccidentals(std::string_view text);

struct NotePrefix
{
    Note note;
    std::size_t length = 0;
};

std::optional<NotePrefix> parseNotePrefix(std::string_view text);
std::expected<NotePrefix, ParseError> readNotePrefix(std::string_view text, std::size_t offset,
                                                     std::string_view expectedMessage);

struct NoteMessages
{
    std::string_view missing;
    std::string_view unknownLetter;
    std::string_view trailing;
};

std::expected<Note, ParseError> parseNoteOnly(std::string_view text, std::size_t offset, const NoteMessages& messages);

} // namespace helpers

std::expected<Note, ParseError> parseNote(std::string_view text);
/// Accepts space-separated note names
std::expected<PitchClassSet, ParseError> parseNoteSet(std::string_view text);

std::string formatAlteration(std::int32_t alteration, Accidentals accidentals);
std::string formatNote(Note note, Accidentals accidentals = Accidentals::Ascii);
std::string withAsciiAccidentals(std::string_view text);

} // namespace guitarcomposer::theory
