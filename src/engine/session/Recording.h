// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/NoteEvent.h"
#include "engine/theory/time/Meter.h"

#include <vector>

namespace guitarcomposer::session
{

struct Recording
{
    std::vector<analysis::NoteEvent> notes{};
    theory::Meter meter{};

    bool operator==(const Recording&) const = default;
};

/// Moves \p take so its first bar starts on the next bar line after \p recording.
/// A \p take with notes needs a time signature that starts at or before its first note.
void appendTake(Recording& recording, const Recording& take);

} // namespace guitarcomposer::session
