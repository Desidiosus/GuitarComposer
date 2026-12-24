// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/math/FloatCompare.h"
#include "engine/progression/Chord.h"

#include <cstddef>
#include <cstdint>
#include <optional>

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

inline constexpr std::int32_t kMaxBarsPerSection = 64;
inline constexpr double kMaxSlotBeats = 256.0;
inline constexpr std::int32_t kMinPassCount = 2;
inline constexpr std::int32_t kMaxPassCount = 16;

struct Repeat
{
    std::size_t startSlot = 0;
    std::size_t bodySlotCount = 1;
    std::int32_t passCount = kMinPassCount;
    /// The last pass skips the first ending.
    std::size_t firstEndingSlotCount = 0;

    [[nodiscard]] std::size_t bodyEnd() const;
    /// Where the end sign stands
    [[nodiscard]] std::size_t end() const;
    [[nodiscard]] bool hasEndings() const;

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
