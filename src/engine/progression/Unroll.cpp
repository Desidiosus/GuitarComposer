// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/Unroll.h"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace guitarcomposer::progression
{
namespace
{

struct PlayedSlot
{
    double startBeats = 0.0;
    std::size_t slotIndex = 0;
    std::int32_t pass = 1;
};

template <typename Visit> void forEachPlayedSlot(const session::Section& section, Visit visit)
{
    double playedBeats = 0.0;
    const auto play = [&](const std::size_t first, const std::size_t end, const std::int32_t pass)
    {
        for (std::size_t index = first; index < end; ++index)
        {
            visit(PlayedSlot{.startBeats = playedBeats, .slotIndex = index, .pass = pass});
            playedBeats += section.slots[index].lengthBeats;
        }
    };

    if (!section.repeat)
    {
        play(0, section.slots.size(), 1);
        return;
    }
    const auto& repeat = *section.repeat;
    play(0, repeat.startSlot, 1);
    for (std::int32_t pass = 1; pass <= repeat.passCount; ++pass)
    {
        const bool isLastPass = pass == repeat.passCount;
        play(repeat.startSlot, isLastPass ? repeat.bodyEnd() : repeat.end(), pass);
    }
    play(repeat.end(), section.slots.size(), 1);
}

} // namespace

UnrolledSection unrollSection(const session::Section& section, const theory::Meter& songMeter)
{
    UnrolledSection unrolled{.meter = session::sectionMeter(section, songMeter)};
    unrolled.chords.reserve(section.slots.size());
    forEachPlayedSlot(section,
                      [&](const PlayedSlot& played)
                      {
                          const auto& [chord, lengthBeats] = section.slots[played.slotIndex];
                          unrolled.lengthBeats = played.startBeats + lengthBeats;
                          if (chord)
                          {
                              unrolled.chords.push_back({.startBeats = played.startBeats,
                                                         .lengthBeats = lengthBeats,
                                                         .chord = *chord,
                                                         .slotIndex = played.slotIndex,
                                                         .pass = played.pass});
                          }
                      });
    return unrolled;
}

double writtenBeatAt(const session::Section& section, const double playedBeats)
{
    std::optional<double> written;
    forEachPlayedSlot(section,
                      [&](const PlayedSlot& played)
                      {
                          if (!written && playedBeats < played.startBeats + section.slots[played.slotIndex].lengthBeats)
                          {
                              written = section.startBeatsOf(played.slotIndex) + playedBeats - played.startBeats;
                          }
                      });
    return written.value_or(section.lengthBeats());
}

} // namespace guitarcomposer::progression
