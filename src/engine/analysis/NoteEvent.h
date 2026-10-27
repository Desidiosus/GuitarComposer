// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace guitarcomposer::analysis
{

inline constexpr int kDefaultVelocity = 100;

struct NoteEvent
{
    double startBeats = 0.0;
    double durationBeats = 0.0;
    int note = 0;
    int velocity = kDefaultVelocity;

    bool operator==(const NoteEvent&) const = default;
};

} // namespace guitarcomposer::analysis
