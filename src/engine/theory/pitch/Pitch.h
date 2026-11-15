// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Errors.h"
#include "engine/theory/pitch/Note.h"

#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

namespace guitarcomposer::theory
{

enum class OctaveConvention : std::uint8_t
{
    MiddleC4,
    MiddleC3
};

class Pitch
{
  public:
    /// The octave is scientific (middle C is C4) and belongs to the letter, so B#3 is MIDI 60.
    Pitch(Note note, std::int32_t octave);

    static Pitch fromMidi(std::int32_t midi, Note spelling);

    [[nodiscard]] Note note() const { return note_; }
    [[nodiscard]] std::int32_t octave() const { return octave_; }
    [[nodiscard]] std::int32_t midi() const;

    bool operator==(const Pitch&) const = default;

  private:
    Note note_;
    std::int32_t octave_ = 4;
};

std::expected<Pitch, ParseError> parsePitch(std::string_view text,
                                            OctaveConvention convention = OctaveConvention::MiddleC4);
std::string formatPitch(Pitch pitch, Accidentals accidentals = Accidentals::Ascii,
                        OctaveConvention convention = OctaveConvention::MiddleC4);

} // namespace guitarcomposer::theory
