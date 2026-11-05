// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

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

    bool operator==(const NoteEvent&) const = default;
};

} // namespace guitarcomposer::analysis
