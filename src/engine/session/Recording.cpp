// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/Recording.h"

#include <algorithm>
#include <ranges>
#include <vector>

namespace guitarcomposer::session
{
namespace
{

double recordingEnd(const std::vector<analysis::NoteEvent>& notes)
{
    return notes.empty() ? 0.0 : std::ranges::max(notes | std::views::transform(analysis::endBeats));
}

} // namespace

void appendTake(Recording& recording, const Recording& take)
{
    if (take.notes.empty())
    {
        return;
    }
    const double shift =
        theory::nextBarLine(recording.meter, recordingEnd(recording.notes)) - take.meter.changes.front().startBeats;
    for (auto signature : take.meter.changes)
    {
        signature.startBeats += shift;
        theory::changeSignature(recording.meter, signature);
    }
    recording.notes.reserve(recording.notes.size() + take.notes.size());
    for (auto note : take.notes)
    {
        note.startBeats += shift;
        recording.notes.push_back(note);
    }
}

} // namespace guitarcomposer::session
