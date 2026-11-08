// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/pitch/Note.h"

#include "engine/theory/Constants.h"
#include "engine/theory/Tokens.h"
#include "engine/theory/pitch/Arithmetic.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <utility>

namespace guitarcomposer::theory
{
namespace
{

constexpr std::array kNaturalPitchClasses{0, 2, 4, 5, 7, 9, 11};
constexpr std::array kLetterFifths{0, 2, 4, -1, 1, 3, 5};
constexpr std::array kLettersByFifths{Letter::F, Letter::C, Letter::G, Letter::D, Letter::A, Letter::E, Letter::B};
constexpr std::string_view kLetterNames = "CDEFGAB";

struct AccidentalSpelling
{
    std::string_view text;
    std::int32_t alteration;
};

constexpr std::array<AccidentalSpelling, 9> kAccidentalSpellings{{
    {.text = kUnicodeDoubleSharp, .alteration = kDoubleSharp},
    {.text = kUnicodeDoubleFlat, .alteration = kDoubleFlat},
    {.text = kUnicodeSharp, .alteration = kSharp},
    {.text = kUnicodeFlat, .alteration = kFlat},
    {.text = kUnicodeNatural, .alteration = kNatural},
    {.text = kAsciiDoubleSharp, .alteration = kDoubleSharp},
    {.text = kAsciiDoubleFlat, .alteration = kDoubleFlat},
    {.text = kAsciiSharp, .alteration = kSharp},
    {.text = kAsciiFlat, .alteration = kFlat},
}};

} // namespace

std::int32_t letterIndex(Letter letter)
{
    return static_cast<std::int32_t>(letter);
}

std::int32_t naturalPitchClass(const Letter letter)
{
    return kNaturalPitchClasses[static_cast<std::size_t>(letterIndex(letter))];
}

Letter letterFromIndex(const std::int32_t index)
{
    return static_cast<Letter>(positiveModulo(index, kLettersPerOctave));
}

Note Note::fromFifths(const std::int32_t fifths)
{
    const std::int32_t shifted = fifths + 1;
    return {kLettersByFifths[static_cast<std::size_t>(positiveModulo(shifted, kFifthsPerSharp))],
            floorDivide(shifted, kFifthsPerSharp)};
}

std::int32_t Note::pitchClass() const
{
    return pitchClassOf(naturalPitchClass(letter_) + alteration_);
}

std::int32_t Note::fifths() const
{
    return kLetterFifths[static_cast<std::size_t>(letterIndex(letter_))] + kFifthsPerSharp * alteration_;
}

bool hasDoubleAccidental(const Note note)
{
    return std::abs(note.alteration()) >= kDoubleSharp;
}

detail::AccidentalPrefix detail::parseAccidentals(const std::string_view text)
{
    AccidentalPrefix result;
    while (result.length < text.size())
    {
        const auto rest = text.substr(result.length);
        const auto match = std::ranges::find_if(kAccidentalSpellings,
                                                [&](const AccidentalSpelling& s) { return rest.starts_with(s.text); });
        if (match == kAccidentalSpellings.end())
        {
            break;
        }
        result.alteration += match->alteration;
        result.length += match->text.size();
    }
    return result;
}

std::optional<detail::NotePrefix> detail::parseNotePrefix(const std::string_view text)
{
    if (text.empty())
    {
        return std::nullopt;
    }

    const auto letterPosition = kLetterNames.find(text.front());
    if (letterPosition == std::string_view::npos)
    {
        return std::nullopt;
    }

    const auto [alteration, length] = parseAccidentals(text.substr(1));
    return NotePrefix{.note = Note(letterFromIndex(static_cast<std::int32_t>(letterPosition)), alteration),
                      .length = 1 + length};
}

std::optional<ParseError> detail::accidentalError(const NotePrefix& prefix, const std::string_view note,
                                                  const std::size_t offset)
{
    if (std::abs(prefix.note.alteration()) <= kDoubleSharp)
    {
        return std::nullopt;
    }
    return ParseError{.position = offset + 1,
                      .token = std::string(note.substr(1, prefix.length - 1)),
                      .message = "too many accidentals"};
}

std::expected<Note, ParseError> parseNote(const std::string_view text)
{
    if (text.empty())
    {
        return std::unexpected(ParseError{.position = 0, .token = "", .message = "missing note"});
    }

    const auto prefix = detail::parseNotePrefix(text);
    if (!prefix)
    {
        return std::unexpected(ParseError{
            .position = 0, .token = std::string(text.substr(0, 1)), .message = "expected a note letter A-G"});
    }

    if (auto error = detail::accidentalError(*prefix, text))
    {
        return std::unexpected(std::move(*error));
    }

    if (prefix->length != text.size())
    {
        return std::unexpected(ParseError{.position = prefix->length,
                                          .token = std::string(text.substr(prefix->length)),
                                          .message = "unexpected text after note"});
    }

    return prefix->note;
}

std::expected<PitchClassSet, ParseError> parseNoteSet(const std::string_view text)
{
    const auto notes = parseTokens<Note>(text, " ", parseNote);
    if (!notes)
    {
        return std::unexpected(notes.error());
    }
    PitchClassSet pitchClasses;
    for (const auto note : *notes)
    {
        pitchClasses = pitchClasses.with(note.pitchClass());
    }
    return pitchClasses;
}

std::string formatAlteration(const std::int32_t alteration, const Accidentals accidentals)
{
    if (accidentals == Accidentals::Unicode)
    {
        if (alteration == kDoubleSharp)
        {
            return std::string(kUnicodeDoubleSharp);
        }
        if (alteration == kDoubleFlat)
        {
            return std::string(kUnicodeDoubleFlat);
        }
    }

    std::string result;
    const std::string_view sharp = accidentals == Accidentals::Unicode ? kUnicodeSharp : kAsciiSharp;
    const std::string_view flat = accidentals == Accidentals::Unicode ? kUnicodeFlat : kAsciiFlat;
    for (std::int32_t i = 0; i < std::abs(alteration); ++i)
    {
        result += alteration > 0 ? sharp : flat;
    }
    return result;
}

std::string formatNote(const Note note, const Accidentals accidentals)
{
    return std::string(1, kLetterNames[static_cast<std::size_t>(letterIndex(note.letter()))]) +
           formatAlteration(note.alteration(), accidentals);
}

} // namespace guitarcomposer::theory
