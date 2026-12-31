// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/pitch/Note.h"

#include "engine/text/Characters.h"
#include "engine/theory/Constants.h"
#include "engine/theory/Tokens.h"
#include "engine/theory/pitch/Arithmetic.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <ranges>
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

helpers::AccidentalPrefix helpers::parseAccidentals(const std::string_view text)
{
    AccidentalPrefix result;
    while (result.length < text.size())
    {
        const auto remaining = text.substr(result.length);
        const auto match = std::ranges::find_if(kAccidentalSpellings, [&](const AccidentalSpelling& s)
                                                { return remaining.starts_with(s.text); });
        if (match == kAccidentalSpellings.end())
        {
            break;
        }
        result.alteration += match->alteration;
        result.length += match->text.size();
    }
    return result;
}

std::optional<helpers::NotePrefix> helpers::parseNotePrefix(const std::string_view text)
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

std::expected<helpers::NotePrefix, ParseError>
helpers::readNotePrefix(const std::string_view text, const std::size_t offset, const std::string_view expectedMessage)
{
    const auto prefix = parseNotePrefix(text);
    if (!prefix)
    {
        return parseFailure(offset, text::firstCharacter(text), std::string(expectedMessage));
    }
    if (std::abs(prefix->note.alteration()) > kDoubleSharp)
    {
        return parseFailure(offset + 1, text.substr(1, prefix->length - 1), "too many accidentals");
    }
    return *prefix;
}

std::expected<Note, ParseError> helpers::parseNoteOnly(const std::string_view text, const std::size_t offset,
                                                       const NoteMessages& messages)
{
    if (text.empty())
    {
        return parseFailure(offset, "", std::string(messages.missing));
    }

    auto prefix = readNotePrefix(text, offset, messages.unknownLetter);
    if (!prefix)
    {
        return std::unexpected(std::move(prefix.error()));
    }

    if (prefix->length != text.size())
    {
        return parseFailure(offset + prefix->length, text.substr(prefix->length), std::string(messages.trailing));
    }

    return prefix->note;
}

std::expected<Note, ParseError> parseNote(const std::string_view text)
{
    return helpers::parseNoteOnly(text, 0,
                                  {.missing = "missing note",
                                   .unknownLetter = "expected a note letter A-G",
                                   .trailing = "unexpected text after note"});
}

std::expected<PitchClassSet, ParseError> parseNoteSet(const std::string_view text)
{
    const auto notes = parseTokens<Note>(text, " ", parseNote);
    if (!notes)
    {
        return std::unexpected(notes.error());
    }
    return PitchClassSet::of(*notes | std::views::transform(&Note::pitchClass));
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

std::string withAsciiAccidentals(const std::string_view text)
{
    std::string result;
    for (std::size_t i = 0; i < text.size();)
    {
        const auto remaining = text.substr(i);
        if (remaining.starts_with(kUnicodeSharp))
        {
            result += kAsciiSharp;
            i += kUnicodeSharp.size();
        }
        else if (remaining.starts_with(kUnicodeFlat))
        {
            result += kAsciiFlat;
            i += kUnicodeFlat.size();
        }
        else
        {
            result += text[i++];
        }
    }
    return result;
}

} // namespace guitarcomposer::theory
