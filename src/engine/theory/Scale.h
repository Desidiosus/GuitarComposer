// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/Note.h"
#include "engine/theory/PitchClassSet.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::theory
{

class Scale
{
  public:
    Scale(Note tonic, const ScaleType& type);

    [[nodiscard]] Note tonic() const { return tonic_; }
    [[nodiscard]] const ScaleType& type() const { return *type_; }

    [[nodiscard]] std::vector<Note> notes() const;
    [[nodiscard]] PitchClassSet pitchClasses() const;
    [[nodiscard]] bool contains(int pitchClass) const;
    [[nodiscard]] std::optional<int> degreeOf(int pitchClass) const;
    [[nodiscard]] std::optional<Note> noteOf(int pitchClass) const;
    [[nodiscard]] Note noteAt(int degree) const;
    [[nodiscard]] bool isHeptatonic() const;
    [[nodiscard]] std::size_t size() const { return type_->formula.size(); }

    bool operator==(const Scale&) const = default;

  private:
    Note tonic_;
    const ScaleType* type_;
};

std::string formatKey(const Scale& key, Accidentals accidentals = Accidentals::Ascii);

} // namespace guitarcomposer::theory
