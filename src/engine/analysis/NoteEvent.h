// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace guitarcomposer::analysis
{

inline constexpr int kDefaultVelocity = 100;

struct NoteEvent
{
    // Quarter-note beats
    double start = 0.0;
    // Quarter-note beats
    double duration = 0.0;
    int note = 0;
    int velocity = kDefaultVelocity;

    bool operator==(const NoteEvent&) const = default;
};

} // namespace guitarcomposer::analysis
