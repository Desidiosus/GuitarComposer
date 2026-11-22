// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ChordRowLayout.h"

#include "engine/analysis/Beats.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace guitarcomposer::plugin
{

namespace
{

float xOf(const double beats, const float beatWidth)
{
    return static_cast<float>(beats) * beatWidth;
}

std::vector<double> barStarts(const analysis::Meter& meter, const double untilBeats)
{
    std::vector<double> starts;
    for (double beat = 0.0; beat <= untilBeats + analysis::kBeatTolerance;
         beat += analysis::barLengthBeats(analysis::signatureAt(meter, beat)))
    {
        starts.push_back(beat);
    }
    return starts;
}

std::vector<RowLine> rowLines(const analysis::Meter& meter, const double gridStepBeats, const double untilBeats,
                              const float beatWidth)
{
    const auto bars = barStarts(meter, untilBeats);
    std::vector<RowLine> lines;
    for (std::size_t index = 0; index < bars.size(); ++index)
    {
        lines.push_back({.x = xOf(bars[index], beatWidth), .bar = static_cast<std::int32_t>(index) + 1});
    }
    const auto steps = static_cast<std::int32_t>(analysis::floorSteps(untilBeats, gridStepBeats));
    auto nextBar = bars.begin();
    for (std::int32_t step = 1; step <= steps; ++step)
    {
        const double beat = step * gridStepBeats;
        nextBar = std::find_if(nextBar, bars.end(),
                               [beat](const double bar) { return bar > beat - analysis::kBeatTolerance; });
        if (nextBar == bars.end() || *nextBar - beat >= analysis::kBeatTolerance)
        {
            lines.push_back({.x = xOf(beat, beatWidth), .bar = 0});
        }
    }
    std::ranges::sort(lines, {}, &RowLine::x);
    return lines;
}

std::size_t nearestBoundary(const ChordRowLayout& layout, const float x)
{
    std::size_t nearest = 0;
    for (std::size_t boundary = 1; boundary <= layout.blocks.size(); ++boundary)
    {
        if (std::abs(boundaryX(layout, boundary) - x) < std::abs(boundaryX(layout, nearest) - x))
        {
            nearest = boundary;
        }
    }
    return nearest;
}

std::optional<RowTarget> edgeAt(const ChordRowLayout& layout, const std::size_t slot, const float x, const float reach)
{
    const auto& block = layout.blocks[slot];
    const float toStart = slot > 0 ? std::abs(block.left - x) : std::numeric_limits<float>::infinity();
    const float toEnd = std::abs(block.right() - x);
    if (std::min(toStart, toEnd) > reach)
    {
        return std::nullopt;
    }
    return RowTarget{.hit = toEnd <= toStart ? RowHit::EndEdge : RowHit::StartEdge, .index = slot};
}

} // namespace

float boundaryX(const ChordRowLayout& layout, const std::size_t boundary)
{
    return boundary < layout.blocks.size() ? layout.blocks[boundary].left : layout.sectionEnd;
}

ChordRowLayout layoutChordRow(const sketch::Section& section, const analysis::Meter& songMeter,
                              const double gridStepBeats, const float beatWidth, const float visibleWidth)
{
    ChordRowLayout layout;
    layout.beatWidth = beatWidth;
    for (std::size_t index = 0; index < section.slots.size(); ++index)
    {
        layout.blocks.push_back({.left = xOf(section.startBeatsOf(index), beatWidth),
                                 .width = xOf(section.slots[index].lengthBeats, beatWidth)});
    }
    layout.sectionEnd = xOf(section.lengthBeats(), beatWidth);

    const float barAtEnd = xOf(sketch::oneBarAt(section, section.slots.size(), songMeter), beatWidth);
    if (!sketch::isFull(section))
    {
        layout.ghost = RowSpan{.left = layout.sectionEnd, .width = barAtEnd};
    }
    const float contentEnd = layout.ghost ? layout.ghost->right() : layout.sectionEnd;
    layout.width = std::max(visibleWidth, contentEnd + barAtEnd);

    const double untilBeats = layout.width / beatWidth;
    layout.lines = rowLines(sketch::sectionMeter(section, songMeter), gridStepBeats, untilBeats, beatWidth);
    return layout;
}

double beatsAt(const ChordRowLayout& layout, const float x)
{
    return x / layout.beatWidth;
}

std::optional<std::size_t> blockAt(const ChordRowLayout& layout, const float x)
{
    const auto found = std::ranges::find_if(layout.blocks, [x](const RowSpan& block) { return block.contains(x); });
    if (found == layout.blocks.end())
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(found - layout.blocks.begin());
}

std::optional<std::size_t> gapAt(const ChordRowLayout& layout, const float x, const float reach)
{
    if (!layout.ghost)
    {
        return std::nullopt;
    }
    for (std::size_t boundary = 1; boundary < layout.blocks.size(); ++boundary)
    {
        if (std::abs(layout.blocks[boundary].left - x) <= reach)
        {
            return boundary;
        }
    }
    return std::nullopt;
}

std::size_t moveTargetAt(const ChordRowLayout& layout, const std::size_t from, const float x, const bool leavesRest)
{
    const auto nearest = nearestBoundary(layout, x);
    return nearest > from && !leavesRest ? nearest - 1 : nearest;
}

std::size_t copyTargetAt(const ChordRowLayout& layout, const float x)
{
    return nearestBoundary(layout, x);
}

RowDrop dropTargetAt(const ChordRowLayout& layout, const sketch::Section& section, const float x)
{
    if (const auto block = blockAt(layout, x); sketch::isRestAt(section, block))
    {
        return {.kind = DropKind::Fill, .index = *block};
    }
    return {.kind = DropKind::Insert, .index = nearestBoundary(layout, x)};
}

std::size_t indexAfterMove(const std::size_t index, const std::size_t from, const std::size_t to,
                           const bool keepsDragged)
{
    if (keepsDragged)
    {
        return index >= to ? index + 1 : index;
    }
    if (index == from)
    {
        return to;
    }
    const std::size_t withoutMoved = index > from ? index - 1 : index;
    return withoutMoved >= to ? withoutMoved + 1 : withoutMoved;
}

bool isEdge(const RowHit hit)
{
    return hit == RowHit::StartEdge || hit == RowHit::EndEdge;
}

RowTarget hitAt(const ChordRowLayout& layout, const float x, const RowBand band,
                const std::optional<std::size_t> selected, const RowReach reach)
{
    if (band == RowBand::Ruler)
    {
        if (const auto gap = gapAt(layout, x, reach.addButton))
        {
            return {.hit = RowHit::Gap, .index = *gap};
        }
        return {};
    }
    if (selected && *selected < layout.blocks.size())
    {
        if (const auto edge = edgeAt(layout, *selected, x, reach.edge))
        {
            return *edge;
        }
    }
    if (const auto block = blockAt(layout, x))
    {
        return {.hit = RowHit::Block, .index = *block};
    }
    if (layout.ghost && layout.ghost->contains(x))
    {
        return {.hit = RowHit::Ghost, .index = layout.blocks.size()};
    }
    return {};
}

} // namespace guitarcomposer::plugin
