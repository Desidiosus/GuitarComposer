// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/Unroll.h"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace guitarcomposer::progression
{
namespace
{

struct PlayedSpan
{
    double startBeats = 0.0;
    double lengthBeats = 0.0;
    /// Empty for the rest bar of a pass without an ending.
    std::optional<std::size_t> slotIndex{};
    std::int32_t pass = 1;
};

template <typename Visit>
void forEachPlayedSpan(const session::Section& section, const theory::Meter& songMeter, Visit visit)
{
    double playedBeats = 0.0;
    const auto emit = [&](const double lengthBeats, const std::optional<std::size_t> slotIndex, const std::int32_t pass)
    {
        visit(PlayedSpan{.startBeats = playedBeats, .lengthBeats = lengthBeats, .slotIndex = slotIndex, .pass = pass});
        playedBeats += lengthBeats;
    };
    const auto play = [&](const std::size_t first, const std::size_t end, const std::int32_t pass)
    {
        for (std::size_t index = first; index < end; ++index)
        {
            emit(section.slots[index].lengthBeats, index, pass);
        }
    };

    if (!section.repeat)
    {
        play(0, section.slots.size(), 1);
        return;
    }
    const auto& repeat = *section.repeat;
    const double restBeats = barLengthBeatsAt(section, repeat.bodyEnd(), songMeter);
    play(0, repeat.startSlot, 1);
    for (std::int32_t pass = 1; pass <= repeat.passCount; ++pass)
    {
        play(repeat.startSlot, repeat.bodyEnd(), pass);
        if (const auto ending = repeat.endingForPass(pass))
        {
            play(repeat.endingStart(*ending), repeat.endingEnd(*ending), pass);
        }
        else if (!repeat.endings.empty() && pass < repeat.passCount)
        {
            emit(restBeats, std::nullopt, pass);
        }
    }
    play(repeat.end(), section.slots.size(), 1);
}

} // namespace

UnrolledSection unrollSection(const session::Section& section, const theory::Meter& songMeter)
{
    UnrolledSection unrolled{.meter = session::sectionMeter(section, songMeter)};
    unrolled.chords.reserve(section.slots.size());
    forEachPlayedSpan(section, songMeter,
                      [&](const PlayedSpan& span)
                      {
                          unrolled.lengthBeats = span.startBeats + span.lengthBeats;
                          if (!span.slotIndex)
                          {
                              return;
                          }
                          if (const auto& chord = section.slots[*span.slotIndex].chord)
                          {
                              unrolled.chords.push_back({.startBeats = span.startBeats,
                                                         .lengthBeats = span.lengthBeats,
                                                         .chord = *chord,
                                                         .slotIndex = *span.slotIndex,
                                                         .pass = span.pass});
                          }
                      });
    return unrolled;
}

double writtenBeatAt(const session::Section& section, const theory::Meter& songMeter, const double playedBeats)
{
    std::optional<double> written;
    forEachPlayedSpan(section, songMeter,
                      [&](const PlayedSpan& span)
                      {
                          if (written || playedBeats >= span.startBeats + span.lengthBeats)
                          {
                              return;
                          }
                          written = span.slotIndex
                                        ? section.startBeatsOf(*span.slotIndex) + playedBeats - span.startBeats
                                        : section.startBeatsOf(section.repeat->end());
                      });
    return written.value_or(section.lengthBeats());
}

} // namespace guitarcomposer::progression
