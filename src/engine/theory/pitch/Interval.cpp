// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/pitch/Interval.h"

#include "engine/theory/Constants.h"
#include "engine/theory/pitch/Arithmetic.h"

#include <array>
#include <charconv>
#include <cstdint>
#include <string_view>

namespace guitarcomposer::theory
{
namespace
{

constexpr std::int32_t kMaxIntervalNumber = 15;
constexpr std::int32_t kMinAlteration = kTripleFlat;
constexpr std::int32_t kMaxAlteration = kDoubleSharp;

constexpr std::array<std::string_view, kLettersPerOctave> kOrdinals{"unison", "second", "third",  "fourth",
                                                                    "fifth",  "sixth",  "seventh"};

std::size_t simpleIndex(const std::int32_t number)
{
    return static_cast<std::size_t>((number - 1) % kLettersPerOctave);
}

Note naturalAbove(const std::int32_t number)
{
    return {letterFromIndex(number - 1), kNatural};
}

bool isPerfectClass(const std::int32_t simpleNumber)
{
    return simpleNumber == 1 || simpleNumber == 4 || simpleNumber == 5;
}

IntervalQuality perfectClassQuality(const std::int32_t alteration)
{
    switch (alteration)
    {
    case kDoubleFlat:
        return IntervalQuality::DoublyDiminished;
    case kFlat:
        return IntervalQuality::Diminished;
    case kNatural:
        return IntervalQuality::Perfect;
    case kSharp:
        return IntervalQuality::Augmented;
    default:
        return alteration < 0 ? IntervalQuality::DoublyDiminished : IntervalQuality::DoublyAugmented;
    }
}

IntervalQuality imperfectClassQuality(const std::int32_t alteration)
{
    switch (alteration)
    {
    case kTripleFlat:
        return IntervalQuality::DoublyDiminished;
    case kDoubleFlat:
        return IntervalQuality::Diminished;
    case kFlat:
        return IntervalQuality::Minor;
    case kNatural:
        return IntervalQuality::Major;
    case kSharp:
        return IntervalQuality::Augmented;
    default:
        return alteration < 0 ? IntervalQuality::DoublyDiminished : IntervalQuality::DoublyAugmented;
    }
}

std::string_view qualityWord(const IntervalQuality quality)
{
    switch (quality)
    {
    case IntervalQuality::DoublyDiminished:
        return "doubly diminished";
    case IntervalQuality::Diminished:
        return "diminished";
    case IntervalQuality::Minor:
        return "minor";
    case IntervalQuality::Major:
        return "major";
    case IntervalQuality::Perfect:
        return "perfect";
    case IntervalQuality::Augmented:
        return "augmented";
    case IntervalQuality::DoublyAugmented:
        return "doubly augmented";
    }
    return "";
}

} // namespace

std::int32_t Interval::simpleNumber() const
{
    return static_cast<std::int32_t>(simpleIndex(number_)) + 1;
}

std::int32_t Interval::semitones() const
{
    return naturalAbove(number_).pitchClass() + kSemitonesPerOctave * ((number_ - 1) / kLettersPerOctave) + alteration_;
}

std::int32_t Interval::pitchClassOffset() const
{
    return positiveModulo(semitones(), kSemitonesPerOctave);
}

std::int32_t Interval::fifths() const
{
    return naturalAbove(number_).fifths() + kFifthsPerSharp * alteration_;
}

IntervalQuality Interval::quality() const
{
    return isPerfectClass(simpleNumber()) ? perfectClassQuality(alteration_) : imperfectClassQuality(alteration_);
}

std::string Interval::token(const Accidentals accidentals) const
{
    return formatAlteration(alteration_, accidentals) + std::to_string(number_);
}

std::string Interval::longName() const
{
    return std::string(qualityWord(quality())) + " " + std::string(kOrdinals[simpleIndex(number_)]);
}

std::expected<Interval, ParseError> parseInterval(const std::string_view token)
{
    const auto [alteration, length] = detail::parseAccidentals(token);
    if (alteration < kMinAlteration || alteration > kMaxAlteration)
    {
        return std::unexpected(
            ParseError{.position = 0, .token = std::string(token), .message = "interval alteration out of range"});
    }

    const auto digits = token.substr(length);
    if (digits.empty())
    {
        return std::unexpected(
            ParseError{.position = length, .token = std::string(token), .message = "missing interval number"});
    }

    std::int32_t number = 0;
    const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), number);
    if (error == std::errc::result_out_of_range)
    {
        return std::unexpected(
            ParseError{.position = length, .token = std::string(digits), .message = "interval number out of range"});
    }
    if (error != std::errc{} || number < 1)
    {
        return std::unexpected(
            ParseError{.position = length, .token = std::string(digits), .message = "invalid interval number"});
    }

    if (number > kMaxIntervalNumber)
    {
        return std::unexpected(
            ParseError{.position = length, .token = std::string(digits), .message = "interval number out of range"});
    }

    if (const auto consumed = static_cast<std::size_t>(end - digits.data()); consumed != digits.size())
    {
        return std::unexpected(ParseError{.position = length + consumed,
                                          .token = std::string(digits.substr(consumed)),
                                          .message = "unexpected text after interval"});
    }

    return Interval(number, alteration);
}

Interval intervalForSemitones(const std::int32_t semitones)
{
    static constexpr std::array kIntervals{kPerfectUnison, kMinorSecond,   kMajorSecond,     kMinorThird,
                                           kMajorThird,    kPerfectFourth, kAugmentedFourth, kPerfectFifth,
                                           kMinorSixth,    kMajorSixth,    kMinorSeventh,    kMajorSeventh};
    return kIntervals[static_cast<std::size_t>(positiveModulo(semitones, kSemitonesPerOctave))];
}

Interval enharmonic(const Interval interval, const std::int32_t steps)
{
    const std::int32_t number = interval.number() + steps;
    return Interval(number, interval.semitones() - Interval(number).semitones());
}

Interval intervalBetween(const Note from, const Note to)
{
    const std::int32_t number =
        positiveModulo(letterIndex(to.letter()) - letterIndex(from.letter()), kLettersPerOctave) + 1;
    const std::int32_t fifthsDifference = to.fifths() - from.fifths();
    const std::int32_t alteration = (fifthsDifference - naturalAbove(number).fifths()) / kFifthsPerSharp;
    return Interval(number, alteration);
}

Note transpose(const Note note, const Interval interval)
{
    return Note::fromFifths(note.fifths() + interval.fifths());
}

PitchClassSet pitchClassMask(const std::span<const Interval> intervals)
{
    PitchClassSet mask;
    for (const auto& interval : intervals)
    {
        mask = mask.with(interval.pitchClassOffset());
    }
    return mask;
}

} // namespace guitarcomposer::theory
