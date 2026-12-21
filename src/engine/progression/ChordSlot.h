// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/math/FloatCompare.h"
#include "engine/progression/Chord.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <vector>

namespace guitarcomposer::progression
{

struct ChordSlot
{
    std::optional<Chord> chord{};
    double lengthBeats = 0.0;

    bool operator==(const ChordSlot& other) const
    {
        return chord == other.chord && math::almostEqual(lengthBeats, other.lengthBeats);
    }
};

inline constexpr std::size_t kMaxSlotsPerSection = 64;
inline constexpr std::int32_t kMaxBarsPerSection = 64;
inline constexpr double kMaxSlotBeats = 256.0;
inline constexpr std::int32_t kMinPassCount = 2;
inline constexpr std::int32_t kMaxPassCount = 16;

struct Ending
{
    std::size_t slotCount = 1;
    /// Counted from 1
    std::set<std::int32_t> passes{};

    bool operator==(const Ending&) const = default;
};

struct Repeat
{
    std::size_t startSlot = 0;
    std::size_t bodySlotCount = 1;
    std::int32_t passCount = kMinPassCount;
    std::vector<Ending> endings{};

    [[nodiscard]] std::size_t bodyEnd() const;
    [[nodiscard]] std::size_t endingStart(std::size_t ending) const;
    [[nodiscard]] std::size_t endingEnd(std::size_t ending) const;
    /// Past the last ending
    [[nodiscard]] std::size_t end() const;
    [[nodiscard]] std::optional<std::size_t> endingForPass(std::int32_t pass) const;

    bool operator==(const Repeat&) const = default;
};

enum class SegmentSource : std::uint8_t
{
    PreviousSlot,
    NextSlot
};

struct InsertPoint
{
    std::size_t index = 0;
    SegmentSource segmentSource = SegmentSource::NextSlot;
};

} // namespace guitarcomposer::progression
