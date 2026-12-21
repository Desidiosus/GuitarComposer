// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/pitch/Interval.h"
#include "engine/theory/pitch/Note.h"
#include "engine/theory/pitch/PitchClassSet.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace guitarcomposer::theory
{

class Chord
{
  public:
    Chord(Note root, std::vector<Interval> formula, std::optional<Note> bass = std::nullopt);

    [[nodiscard]] Note root() const { return root_; }
    [[nodiscard]] const std::vector<Interval>& formula() const { return formula_; }
    [[nodiscard]] std::optional<Note> bass() const { return bass_; }

    [[nodiscard]] std::vector<Note> notes() const;
    [[nodiscard]] PitchClassSet rootRelativeMask() const;
    [[nodiscard]] PitchClassSet pitchClasses() const;
    [[nodiscard]] std::int32_t bassPitchClass() const;
    [[nodiscard]] std::optional<Interval> bassInterval() const;
    [[nodiscard]] bool hasInterval(Interval interval) const;

    [[nodiscard]] Chord withBass(std::optional<Note> bass) const;
    [[nodiscard]] Chord withoutBass() const;
    /// A bass from outside the chord stays, as in C/D.
    [[nodiscard]] Chord withoutInversion() const;
    [[nodiscard]] Chord transposed(Interval interval) const;

    bool operator==(const Chord&) const = default;

  private:
    Note root_;
    std::vector<Interval> formula_;
    std::optional<Note> bass_;
};

} // namespace guitarcomposer::theory
