// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/scales/Scale.h"

#include "engine/theory/Constants.h"
#include "engine/theory/pitch/Arithmetic.h"

#include <array>
#include <cassert>
#include <cstdint>

namespace guitarcomposer::theory
{

Scale::Scale(const Note tonic, const ScaleType& type) : tonic_(tonic), type_(&type) {}

std::vector<Note> Scale::notes() const
{
    std::vector<Note> result;
    for (const auto& interval : type_->formula)
    {
        result.push_back(transpose(tonic_, interval));
    }
    return result;
}

PitchClassSet Scale::pitchClasses() const
{
    return type_->mask.transposed(tonic_.pitchClass());
}

bool Scale::contains(const std::int32_t pitchClass) const
{
    return pitchClasses().contains(pitchClass);
}

std::optional<std::int32_t> Scale::degreeOf(const std::int32_t pitchClass) const
{
    const std::int32_t offset = positiveModulo(pitchClass - tonic_.pitchClass(), kSemitonesPerOctave);
    for (std::size_t index = 0; index < type_->formula.size(); ++index)
    {
        if (type_->formula[index].pitchClassOffset() == offset)
        {
            return static_cast<std::int32_t>(index) + 1;
        }
    }
    return std::nullopt;
}

std::optional<Note> Scale::noteOf(const std::int32_t pitchClass) const
{
    const auto degree = degreeOf(pitchClass);
    if (!degree)
    {
        return std::nullopt;
    }
    return noteAt(*degree);
}

Note Scale::noteAt(const std::int32_t degree) const
{
    assert(degree >= 1 && static_cast<std::size_t>(degree) <= size());
    return transpose(tonic_, type_->formula[static_cast<std::size_t>(degree - 1)]);
}

bool Scale::isHeptatonic() const
{
    if (type_->formula.size() != kLettersPerOctave)
    {
        return false;
    }
    std::array<bool, kLettersPerOctave> seen{};
    for (const auto& interval : type_->formula)
    {
        auto& slot = seen[static_cast<std::size_t>(interval.simpleNumber() - 1)];
        if (slot)
        {
            return false;
        }
        slot = true;
    }
    return true;
}

std::string formatKey(const Scale& key, const Accidentals accidentals)
{
    return formatNote(key.tonic(), accidentals) + " " + key.type().name;
}

} // namespace guitarcomposer::theory
