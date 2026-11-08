// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/instrument/Tuning.h"

#include "engine/theory/Tokens.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>

namespace guitarcomposer::guitar
{

std::int32_t Tuning::openMidi(const std::int32_t string) const
{
    return strings[static_cast<std::size_t>(string)].midi();
}

std::vector<std::int32_t> Tuning::intervals() const
{
    std::vector<std::int32_t> result;
    for (std::int32_t string = 1; string < stringCount(); ++string)
    {
        result.push_back(openMidi(string) - openMidi(string - 1));
    }
    return result;
}

Tuning standardTuning()
{
    using theory::Letter;
    using theory::Note;
    using theory::Pitch;
    return Tuning{.id = "standard",
                  .name = "Standard",
                  .category = TuningCategory::Standard,
                  .strings = {Pitch(Note(Letter::E, 0), 2), Pitch(Note(Letter::A, 0), 2), Pitch(Note(Letter::D, 0), 3),
                              Pitch(Note(Letter::G, 0), 3), Pitch(Note(Letter::B, 0), 3),
                              Pitch(Note(Letter::E, 0), 4)}};
}

bool isValidStringCount(const std::size_t count)
{
    return std::cmp_greater_equal(count, kMinStrings) && std::cmp_less_equal(count, kMaxStrings);
}

std::string stringCountError()
{
    return "a tuning needs " + std::to_string(kMinStrings) + " to " + std::to_string(kMaxStrings) + " strings";
}

bool isSupportedTuning(const Tuning& tuning)
{
    return tuning.stringCount() == kSupportedStringCount && tuning.category != TuningCategory::Bass &&
           tuning.category != TuningCategory::Other;
}

bool sameStringGaps(const Tuning& first, const Tuning& second)
{
    return first.intervals() == second.intervals();
}

std::expected<Tuning, theory::ParseError> parseTuning(const std::string_view text)
{
    auto strings = theory::parseTokens<theory::Pitch>(text, " ", [](const std::string_view token)
                                                      { return theory::parsePitch(token); });
    if (!strings)
    {
        return std::unexpected(std::move(strings.error()));
    }

    Tuning tuning{
        .id = kCustomTuningId, .name = "Custom", .category = TuningCategory::Custom, .strings = *std::move(strings)};
    if (!isValidStringCount(tuning.strings.size()))
    {
        return std::unexpected(
            theory::ParseError{.position = 0, .token = std::string(text), .message = stringCountError()});
    }
    return tuning;
}

std::string formatTuning(const Tuning& tuning, const theory::Accidentals accidentals)
{
    std::string text;
    for (const auto& pitch : tuning.strings)
    {
        text += (text.empty() ? "" : " ") + theory::formatPitch(pitch, accidentals);
    }
    return text;
}

} // namespace guitarcomposer::guitar
