// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "engine/sketch/Section.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

struct RowSpan
{
    float left = 0.0f;
    float width = 0.0f;

    [[nodiscard]] float right() const { return left + width; }
    [[nodiscard]] bool contains(const float x) const { return x >= left && x < right(); }
};

struct RowLine
{
    float x = 0.0f;
    /// Counted from 1 on bar lines, 0 on grid lines.
    std::int32_t bar = 0;
};

struct ChordRowLayout
{
    float beatWidth = 0.0f;
    std::vector<RowSpan> blocks;
    std::optional<RowSpan> ghost;
    float sectionEnd = 0.0f;
    float width = 0.0f;
    /// Bar and grid lines in x order.
    std::vector<RowLine> lines;
};

enum class RowHit : std::uint8_t
{
    None,
    Block,
    StartEdge,
    EndEdge,
    Gap,
    Ghost
};

struct RowTarget
{
    RowHit hit = RowHit::None;
    std::size_t index = 0;

    bool operator==(const RowTarget&) const = default;
};

enum class RowBand : std::uint8_t
{
    Ruler,
    Chords
};

struct RowReach
{
    float addButton = 0.0f;
    float edge = 0.0f;
};

ChordRowLayout layoutChordRow(const sketch::Section& section, const analysis::Meter& songMeter, double gridStepBeats,
                              float beatWidth, float visibleWidth);
double beatsAt(const ChordRowLayout& layout, float x);
std::optional<std::size_t> blockAt(const ChordRowLayout& layout, float x);
std::optional<std::size_t> gapAt(const ChordRowLayout& layout, float x, float reach);
std::size_t moveTargetAt(const ChordRowLayout& layout, std::size_t from, float x, bool leavesRest);
std::size_t indexAfterMove(std::size_t index, std::size_t from, std::size_t to, bool leavesRest);
bool isEdge(RowHit hit);
RowTarget hitAt(const ChordRowLayout& layout, float x, RowBand band, std::optional<std::size_t> selected,
                RowReach reach);

} // namespace guitarcomposer::plugin
