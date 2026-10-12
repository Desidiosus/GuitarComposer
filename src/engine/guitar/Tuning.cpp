// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/Tuning.h"

#include <algorithm>
#include <cstddef>
#include <string>

namespace guitarcomposer::guitar
{

int Tuning::openMidi(const int string) const
{
    return strings[static_cast<std::size_t>(string)].midi();
}

std::vector<int> Tuning::intervals() const
{
    std::vector<int> result;
    for (int string = 1; string < stringCount(); ++string)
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
                  .strings = {Pitch(Note(Letter::E, 0), 2), Pitch(Note(Letter::A, 0), 2),
                              Pitch(Note(Letter::D, 0), 3), Pitch(Note(Letter::G, 0), 3),
                              Pitch(Note(Letter::B, 0), 3), Pitch(Note(Letter::E, 0), 4)}};
}

std::string stringCountError()
{
    return "a tuning needs " + std::to_string(kMinStrings) + " to " + std::to_string(kMaxStrings) +
           " strings";
}

std::expected<Tuning, theory::ParseError> parseTuning(const std::string_view text)
{
    Tuning tuning{.id = kCustomTuningId, .name = "Custom", .category = TuningCategory::Custom, .strings = {}};
    std::size_t position = 0;
    while (position < text.size())
    {
        if (text[position] == ' ')
        {
            ++position;
            continue;
        }
        const auto end = std::min(text.find(' ', position), text.size());
        const auto token = text.substr(position, end - position);
        auto pitch = theory::parsePitch(token);
        if (!pitch)
        {
            auto error = pitch.error();
            error.position += position;
            return std::unexpected(std::move(error));
        }
        tuning.strings.push_back(*pitch);
        position = end;
    }

    if (tuning.stringCount() < kMinStrings || tuning.stringCount() > kMaxStrings)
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
