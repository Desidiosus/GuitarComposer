// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ChordRowLayout.h"

#include "engine/analysis/Beats.h"
#include "engine/math/FloatCompare.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <ranges>

namespace guitarcomposer::plugin
{

namespace
{

constexpr float kInsertEdgeShare = 0.25f;
constexpr float kMaxInsertEdgeBeats = 1.0f;
constexpr float kMaxResizeShare = 0.25f;

float xOf(const double beats, const float beatWidth)
{
    return static_cast<float>(beats) * beatWidth;
}

std::vector<RowSign> repeatSigns(const sketch::Section& section)
{
    if (!section.repeat)
    {
        return {};
    }
    const auto& repeat = *section.repeat;
    return {
        {.kind = SignKind::RepeatStart, .beats = section.startBeatsOf(repeat.startSlot), .boundary = repeat.startSlot},
        {.kind = SignKind::RepeatEnd, .beats = section.startBeatsOf(repeat.bodyEnd()), .boundary = repeat.bodyEnd()}};
}

void addGridLinesInBar(std::vector<RowLine>& lines, const ChordRowLayout& layout, const double barStart,
                       const double from, const double until)
{
    const double grid = layout.gridStepBeats;
    for (auto step = static_cast<std::int64_t>(analysis::ceilSteps(std::max(barStart, from), grid));
         static_cast<double>(step) * grid < until; ++step)
    {
        if (const double beat = static_cast<double>(step) * grid; beat - barStart >= analysis::kBeatTolerance)
        {
            lines.push_back({.x = xAt(layout, beat), .bar = 0});
        }
    }
}

float resizeReachAt(const ChordRowLayout& layout, const std::size_t slot, const float x, const float maxReach)
{
    const auto& blocks = layout.blocks;
    const auto& block = blocks[slot];
    float narrowest = block.width;
    if (slot > 0 && x < block.left)
    {
        narrowest = std::min(narrowest, blocks[slot - 1].width);
    }
    if (slot + 1 < blocks.size() && x > block.right())
    {
        narrowest = std::min(narrowest, blocks[slot + 1].width);
    }
    return std::min(maxReach, narrowest * kMaxResizeShare);
}

std::optional<RowTarget> edgeAt(const ChordRowLayout& layout, const std::size_t slot, const float x,
                                const float maxReach)
{
    const auto& block = layout.blocks[slot];
    const bool hasStartEdge = slot > 0 && !signReplacesLineAt(layout, block.left);
    const float toStart = hasStartEdge ? std::abs(block.left - x) : std::numeric_limits<float>::infinity();
    const float toEnd = std::abs(block.right() - x);
    if (std::min(toStart, toEnd) > resizeReachAt(layout, slot, x, maxReach))
    {
        return std::nullopt;
    }
    return RowTarget{.hit = toEnd <= toStart ? RowHit::EndEdge : RowHit::StartEdge, .index = slot};
}

bool isInMiddle(const ChordRowLayout& layout, const RowSpan& block, const float x)
{
    const float edge = std::min(block.width * kInsertEdgeShare, kMaxInsertEdgeBeats * layout.beatWidth);
    return x >= block.left + edge && x < block.right() - edge;
}

bool isReplacedAt(const ChordRowLayout& layout, const sketch::Section& section, const std::size_t slot, const float x)
{
    return sketch::isRestAt(section, slot) || isInMiddle(layout, layout.blocks[slot], x);
}

bool isInSignArea(const ChordRowLayout& layout, const RowSign& sign, const float x)
{
    return x >= sign.left && x < sign.left + layout.signWidth;
}

sketch::SegmentSource outsideSegmentSource(const RowSign& sign)
{
    return sign.kind == SignKind::RepeatStart ? sketch::SegmentSource::PreviousSlot : sketch::SegmentSource::NextSlot;
}

std::optional<RowSign> signWithAreaAt(const ChordRowLayout& layout, const float x)
{
    const auto found =
        std::ranges::find_if(layout.signs, [&layout, x](const RowSign& sign) { return isInSignArea(layout, sign, x); });
    return found == layout.signs.end() ? std::nullopt : std::optional(*found);
}

bool changesSection(const sketch::Section& section, const std::size_t from, const RowDrop drop)
{
    auto moved = section;
    return sketch::moveSlot(moved, from, drop.index, drop.segmentSource) && moved != section;
}

bool eitherIsRest(const sketch::Section& section, const std::size_t first, const std::size_t second)
{
    return sketch::isRestAt(section, first) || sketch::isRestAt(section, second);
}

float distanceToBoundary(const ChordRowLayout& layout, const std::size_t boundary, const float x)
{
    return std::abs(boundaryX(layout, boundary) - x);
}

std::size_t nearestBoundary(const ChordRowLayout& layout, const std::size_t first, const std::size_t end, const float x)
{
    const auto distance = [&](const std::size_t boundary) { return distanceToBoundary(layout, boundary, x); };
    return *std::ranges::min_element(std::views::iota(first, end), {}, distance);
}

} // namespace

float boundaryX(const ChordRowLayout& layout, const std::size_t boundary)
{
    return boundary < layout.blocks.size() ? layout.blocks[boundary].left : layout.sectionEnd;
}

bool signReplacesLineAt(const ChordRowLayout& layout, const float x)
{
    return std::ranges::any_of(layout.signs, [&layout, x](const RowSign& sign)
                               { return math::almostEqual(sign.left + layout.signWidth, x); });
}

ChordRowLayout layoutChordRow(const sketch::Section& section, const analysis::Meter& songMeter,
                              const double gridStepBeats, const RowScale scale, const float visibleWidth)
{
    ChordRowLayout layout;
    layout.beatWidth = scale.beatWidth;
    layout.signWidth = scale.signWidth;
    layout.signs = repeatSigns(section);
    for (auto& sign : layout.signs)
    {
        sign.left = xAt(layout, sign.beats) - layout.signWidth;
    }
    for (std::size_t index = 0; index < section.slots.size(); ++index)
    {
        layout.blocks.push_back({.left = xAt(layout, section.startBeatsOf(index)),
                                 .width = xOf(section.slots[index].lengthBeats, scale.beatWidth)});
    }
    layout.sectionEnd = xAt(layout, section.lengthBeats());

    const float barAtEnd = xOf(sketch::oneBarAt(section, section.slots.size(), songMeter), scale.beatWidth);
    if (!sketch::isFull(section))
    {
        layout.ghost = RowSpan{.left = layout.sectionEnd, .width = barAtEnd};
    }
    const float contentEnd = layout.ghost ? layout.ghost->right() : layout.sectionEnd;
    layout.width = std::max(visibleWidth, contentEnd + barAtEnd);
    layout.meter = sketch::sectionMeter(section, songMeter);
    layout.gridStepBeats = gridStepBeats;
    return layout;
}

double beatsAt(const ChordRowLayout& layout, const float x)
{
    float signWidths = 0.0f;
    for (const auto& sign : layout.signs)
    {
        if (x < sign.left)
        {
            break;
        }
        if (isInSignArea(layout, sign, x))
        {
            return sign.beats;
        }
        signWidths += layout.signWidth;
    }
    return (x - signWidths) / layout.beatWidth;
}

float xAt(const ChordRowLayout& layout, const double beats)
{
    const auto signsUpTo = std::ranges::count_if(layout.signs, [beats](const RowSign& sign)
                                                 { return sign.beats <= beats + analysis::kBeatTolerance; });
    return xOf(beats, layout.beatWidth) + static_cast<float>(signsUpTo) * layout.signWidth;
}

std::vector<RowLine> linesBetween(const ChordRowLayout& layout, const float left, const float right)
{
    const double from = std::max(0.0, beatsAt(layout, left));
    const double until = std::min(beatsAt(layout, right), beatsAt(layout, layout.width)) + analysis::kBeatTolerance;
    std::vector<RowLine> lines;
    auto [bar, barStart] = analysis::barStartAt(layout.meter, from);
    while (barStart <= until)
    {
        if (barStart >= from - analysis::kBeatTolerance)
        {
            lines.push_back({.x = xAt(layout, barStart), .bar = bar});
        }
        const double nextBar = barStart + analysis::barLengthBeats(analysis::signatureAt(layout.meter, barStart));
        addGridLinesInBar(lines, layout, barStart, from, std::min(until, nextBar - analysis::kBeatTolerance));
        barStart = nextBar;
        ++bar;
    }
    return lines;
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
    if (!layout.ghost || layout.blocks.size() < 2)
    {
        return std::nullopt;
    }
    const auto nearest = nearestBoundary(layout, 1, layout.blocks.size(), x);
    return distanceToBoundary(layout, nearest, x) <= reach ? std::optional(nearest) : std::nullopt;
}

std::optional<RowSign> signAt(const ChordRowLayout& layout, const std::size_t boundary)
{
    const auto found =
        std::ranges::find_if(layout.signs, [boundary](const RowSign& sign) { return sign.boundary == boundary; });
    return found == layout.signs.end() ? std::nullopt : std::optional(*found);
}

std::size_t insertBoundaryAt(const ChordRowLayout& layout, const float x)
{
    return insertDropAt(layout, x).index;
}

RowDrop insertDropAt(const ChordRowLayout& layout, const float x)
{
    if (const auto sign = signWithAreaAt(layout, x))
    {
        return {.kind = DropKind::Insert, .index = sign->boundary, .segmentSource = outsideSegmentSource(*sign)};
    }
    const auto boundary = nearestBoundary(layout, 0, layout.blocks.size() + 1, x);
    const auto sign = signAt(layout, boundary);
    const bool beforeSign = sign && x < sign->left;
    return {.kind = DropKind::Insert,
            .index = boundary,
            .segmentSource = beforeSign ? sketch::SegmentSource::PreviousSlot : sketch::SegmentSource::NextSlot};
}

float insertX(const ChordRowLayout& layout, const RowDrop drop)
{
    const auto sign = signAt(layout, drop.index);
    return sign && drop.segmentSource == sketch::SegmentSource::PreviousSlot ? sign->left
                                                                             : boundaryX(layout, drop.index);
}

RowDrop dropTargetAt(const ChordRowLayout& layout, const sketch::Section& section, const float x)
{
    if (const auto block = blockAt(layout, x); block && isReplacedAt(layout, section, *block, x))
    {
        return {.kind = DropKind::Replace, .index = *block};
    }
    return insertDropAt(layout, x);
}

std::optional<RowDrop> slotDropAt(const ChordRowLayout& layout, const sketch::Section& section, const std::size_t from,
                                  const float x, const bool copying)
{
    const auto drop = dropTargetAt(layout, section, x);
    if (drop == RowDrop{.kind = DropKind::Replace, .index = from})
    {
        return std::nullopt;
    }
    if (copying || (drop.kind == DropKind::Replace && eitherIsRest(section, from, drop.index)))
    {
        return drop;
    }
    const auto insert = insertDropAt(layout, x);
    const auto point = sketch::insertPointForMove(section, std::array{from},
                                                  {.index = insert.index, .segmentSource = insert.segmentSource});
    const RowDrop target{.kind = DropKind::Insert, .index = point.index, .segmentSource = point.segmentSource};
    return target.index == from && !changesSection(section, from, target) ? std::nullopt : std::optional(target);
}

std::size_t indexAfterDrop(const std::size_t index, const std::span<const std::size_t> removed, const std::size_t first,
                           const std::size_t landedCount)
{
    const std::size_t taken = sketch::boundaryAfterRemoving(index, removed);
    return taken >= first ? taken + landedCount : taken;
}

bool isEdge(const RowHit hit)
{
    return hit == RowHit::StartEdge || hit == RowHit::EndEdge;
}

float leftInsideRow(const float left, const float width, const float rowWidth)
{
    return std::clamp(left, 0.0f, std::max(0.0f, rowWidth - width));
}

float lengthLabelLeft(const RowSpan& block, const RowEdge dragged, const float labelWidth, const float rowWidth)
{
    const float left = dragged == RowEdge::Start ? block.left : block.right() - labelWidth;
    return leftInsideRow(left, labelWidth, rowWidth);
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

std::vector<RowSpan> liftedSpans(const ChordRowLayout& layout, const std::span<const std::size_t> dragged,
                                 const std::size_t grabbed)
{
    const auto grabbedPosition = static_cast<std::size_t>(std::ranges::find(dragged, grabbed) - dragged.begin());
    std::vector<RowSpan> spans(dragged.size());
    float left = layout.blocks[grabbed].left;
    for (std::size_t position = grabbedPosition; position < dragged.size(); ++position)
    {
        const float width = layout.blocks[dragged[position]].width;
        spans[position] = {.left = left, .width = width};
        left += width;
    }
    left = layout.blocks[grabbed].left;
    for (std::size_t position = grabbedPosition; position-- > 0;)
    {
        const float width = layout.blocks[dragged[position]].width;
        left -= width;
        spans[position] = {.left = left, .width = width};
    }
    return spans;
}

} // namespace guitarcomposer::plugin
