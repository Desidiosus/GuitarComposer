// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/pitch/Pitch.h"

#include "engine/theory/Constants.h"
#include "engine/theory/pitch/Arithmetic.h"

#include <cassert>
#include <charconv>
#include <cstdint>
#include <utility>

namespace guitarcomposer::theory
{
namespace
{

constexpr std::int32_t kLowestSafeOctave = -2;
constexpr std::int32_t kHighestSafeOctave = 11;

std::int32_t displayOffset(const OctaveConvention convention)
{
    return convention == OctaveConvention::MiddleC3 ? 1 : 0;
}

bool isOctaveSafeForArithmetic(const std::int32_t octave)
{
    return octave >= kLowestSafeOctave && octave <= kHighestSafeOctave;
}

std::expected<std::int32_t, ParseError> parseOctave(const std::string_view text, const std::size_t start)
{
    const auto octaveText = text.substr(start);
    if (octaveText.empty())
    {
        return std::unexpected(ParseError{.position = start, .token = "", .message = "missing octave"});
    }

    std::int32_t octave = 0;
    const auto [end, error] = std::from_chars(octaveText.data(), octaveText.data() + octaveText.size(), octave);
    if (error != std::errc{})
    {
        return std::unexpected(
            ParseError{.position = start, .token = std::string(octaveText), .message = "invalid octave"});
    }

    if (const auto consumed = start + static_cast<std::size_t>(end - octaveText.data()); consumed != text.size())
    {
        return std::unexpected(ParseError{.position = consumed,
                                          .token = std::string(text.substr(consumed)),
                                          .message = "unexpected text after octave"});
    }

    if (!isOctaveSafeForArithmetic(octave))
    {
        return std::unexpected(
            ParseError{.position = start, .token = std::string(octaveText), .message = "octave out of range"});
    }
    return octave;
}

} // namespace

Pitch::Pitch(const Note note, const std::int32_t octave) : note_(note), octave_(octave) {}

Pitch Pitch::fromMidi(const std::int32_t midi, Note spelling)
{
    assert(spelling.pitchClass() == positiveModulo(midi, kSemitonesPerOctave));
    const std::int32_t letterBase = naturalPitchClass(spelling.letter()) + spelling.alteration();
    return {spelling, (midi - letterBase) / kSemitonesPerOctave + kLowestMidiOctave};
}

std::int32_t Pitch::midi() const
{
    return kSemitonesPerOctave * (octave_ - kLowestMidiOctave) + naturalPitchClass(note_.letter()) + note_.alteration();
}

std::expected<Pitch, ParseError> parsePitch(const std::string_view text, const OctaveConvention convention)
{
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

    const auto displayedOctave = parseOctave(text, prefix->length);
    if (!displayedOctave)
    {
        return std::unexpected(displayedOctave.error());
    }

    const Pitch pitch(prefix->note, *displayedOctave + displayOffset(convention));
    if (pitch.midi() < kLowestMidiNote || pitch.midi() > kHighestMidiNote)
    {
        return std::unexpected(ParseError{.position = prefix->length,
                                          .token = std::string(text.substr(prefix->length)),
                                          .message = "pitch outside MIDI range"});
    }
    return pitch;
}

std::string formatPitch(const Pitch pitch, const Accidentals accidentals, const OctaveConvention convention)
{
    return formatNote(pitch.note(), accidentals) + std::to_string(pitch.octave() - displayOffset(convention));
}

} // namespace guitarcomposer::theory
