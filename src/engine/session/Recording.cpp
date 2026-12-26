// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/Recording.h"

#include <algorithm>
#include <ranges>

namespace guitarcomposer::session
{
namespace
{

double recordingEnd(const std::span<const analysis::NoteEvent> recording)
{
    return recording.empty() ? 0.0 : std::ranges::max(recording | std::views::transform(analysis::endBeats));
}

} // namespace

void appendTake(std::vector<analysis::NoteEvent>& recording, const std::span<const analysis::NoteEvent> take,
                const theory::Meter& songMeter)
{
    if (take.empty())
    {
        return;
    }
    const double shift = theory::nextBarLine(songMeter, recordingEnd(recording)) - take.front().startBeats;
    recording.reserve(recording.size() + take.size());
    for (auto note : take)
    {
        note.startBeats += shift;
        recording.push_back(note);
    }
}

} // namespace guitarcomposer::session
