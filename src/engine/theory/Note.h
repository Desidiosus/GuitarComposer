// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Errors.h"
#include "engine/theory/PitchClassSet.h"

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

int letterIndex(Letter letter);
int naturalPitchClass(Letter letter);
Letter letterFromIndex(int index);

class Note
{
  public:
    constexpr Note() = default;
    constexpr Note(const Letter letter, const int alteration) : letter_(letter), alteration_(alteration) {}

    static Note fromFifths(int fifths);

    [[nodiscard]] Letter letter() const { return letter_; }
    [[nodiscard]] int alteration() const { return alteration_; }
    [[nodiscard]] int pitchClass() const;
    [[nodiscard]] int fifths() const;

    bool operator==(const Note&) const = default;

  private:
    Letter letter_ = Letter::C;
    int alteration_ = 0;
};

namespace detail
{

struct AccidentalPrefix
{
    int alteration = 0;
    std::size_t length = 0;
};

AccidentalPrefix parseAccidentals(std::string_view text);

struct NotePrefix
{
    Note note;
    std::size_t length = 0;
};

std::optional<NotePrefix> parseNotePrefix(std::string_view text);
std::optional<ParseError> accidentalError(const NotePrefix& prefix, std::string_view note,
                                          std::size_t offset = 0);

} // namespace detail

std::expected<Note, ParseError> parseNote(std::string_view text);
// Accepts space-separated note names
std::expected<PitchClassSet, ParseError> parseNoteSet(std::string_view text);

std::string formatAlteration(int alteration, Accidentals accidentals);
std::string formatNote(Note note, Accidentals accidentals = Accidentals::Ascii);

} // namespace guitarcomposer::theory
