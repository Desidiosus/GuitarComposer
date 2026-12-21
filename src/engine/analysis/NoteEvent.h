// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/math/FloatCompare.h"

#include <cstdint>

namespace guitarcomposer::analysis
{

inline constexpr std::int32_t kDefaultVelocity = 100;

struct NoteEvent
{
    double startBeats = 0.0;
    double durationBeats = 0.0;
    std::int32_t note = 0;
    std::int32_t velocity = kDefaultVelocity;

    bool operator==(const NoteEvent& other) const
    {
        return math::almostEqual(startBeats, other.startBeats) &&
               math::almostEqual(durationBeats, other.durationBeats) && note == other.note &&
               velocity == other.velocity;
    }
};

inline double endBeats(const NoteEvent& note)
{
    return note.startBeats + note.durationBeats;
}

} // namespace guitarcomposer::analysis
