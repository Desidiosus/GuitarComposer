// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordRowLayout.h"

#include "engine/math/FloatCompare.h"
#include "engine/progression/Repeat.h"
#include "engine/progression/SectionEdit.h"
#include "engine/progression/Slots.h"
#include "engine/theory/time/Beats.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <ranges>
#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

constexpr float kInsertZoneFraction = 0.25f;
constexpr float kMaxInsertZoneBeats = 1.0f;
constexpr float kMaxEdgeHitFraction = 0.25f;

float xOf(const double beats, const float beatWidth)
{
    return static_cast<float>(beats) * beatWidth;
}

float signAreaWidth(const session::Section& section, const SignKind kind, const RowWidths widths)
{
    const bool isBracketed = kind == SignKind::RepeatEnd && session::hasEndings(section);
    return isBracketed ? std::max(widths.signWidth, widths.bracketedEndSignAreaMinWidth) : widths.signWidth;
}

RowSign rowSignAt(const session::Section& section, const SignPosition position, const RowWidths widths)
{
    return {.kind = position.kind,
            .beats = section.startBeatsOf(position.index),
            .area = {.width = signAreaWidth(section, position.kind, widths)},
            .index = position.index};
}

std::optional<RepeatSigns> repeatSignsOf(const session::Section& section, const RowWidths widths)
{
    if (!section.repeat)
    {
        return std::nullopt;
    }
    const auto& repeat = *section.repeat;
    return RepeatSigns{.start = rowSignAt(section, {.kind = SignKind::RepeatStart, .index = repeat.startSlot}, widths),
                       .end = rowSignAt(section, {.kind = SignKind::RepeatEnd, .index = repeat.end()}, widths)};
}

void addGridLinesInBar(std::vector<RowLine>& lines, const ChordRowLayout& layout, const double barStart,
                       const double from, const double until)
{
    const double grid = layout.gridStepBeats;
    for (auto step = static_cast<std::int64_t>(theory::ceilSteps(std::max(barStart, from), grid));
         static_cast<double>(step) * grid < until; ++step)
    {
        if (const double beat = static_cast<double>(step) * grid; beat - barStart >= theory::kBeatTolerance)
        {
            lines.push_back({.x = xAt(layout, beat), .barNumber = std::nullopt});
        }
    }
}

float edgeHitDistanceAt(const ChordRowLayout& layout, const std::size_t slot, const float x, const float maxDistance)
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
    return std::min(maxDistance, narrowest * kMaxEdgeHitFraction);
}

std::optional<RowHit> edgeAt(const ChordRowLayout& layout, const std::size_t slot, const float x,
                             const float maxDistance)
{
    const auto& block = layout.blocks[slot];
    const bool hasStartEdge = slot > 0 && !signReplacesLineAt(layout, block.left);
    const float toStart = hasStartEdge ? std::abs(block.left - x) : std::numeric_limits<float>::infinity();
    const float toEnd = std::abs(block.right() - x);
    if (std::min(toStart, toEnd) > edgeHitDistanceAt(layout, slot, x, maxDistance))
    {
        return std::nullopt;
    }
    return RowHit{.kind = toEnd <= toStart ? RowHitKind::EndEdge : RowHitKind::StartEdge, .index = slot};
}

std::optional<RowHit> selectedChordEdgeAt(const ChordRowLayout& layout, const std::vector<std::size_t>& selected,
                                          const float x, const float maxDistance)
{
    for (const auto slot : selected)
    {
        if (slot >= layout.blocks.size())
        {
            break;
        }
        const auto edge = edgeAt(layout, slot, x, maxDistance);
        if (!edge)
        {
            continue;
        }
        const bool followsSelected = slot > 0 && std::ranges::binary_search(selected, slot - 1);
        if (edge->kind == RowHitKind::EndEdge || !followsSelected)
        {
            return edge;
        }
    }
    return std::nullopt;
}

bool isInReplaceZone(const ChordRowLayout& layout, const RowSpan& block, const float x)
{
    const float insertZoneWidth = std::min(block.width * kInsertZoneFraction, kMaxInsertZoneBeats * layout.beatWidth);
    return x >= block.left + insertZoneWidth && x < block.right() - insertZoneWidth;
}

bool isReplaceDropAt(const ChordRowLayout& layout, const session::Section& section, const std::size_t slot,
                     const float x)
{
    return progression::isRestAt(section, slot) || isInReplaceZone(layout, layout.blocks[slot], x);
}

std::vector<RowSign> signsTakingSpace(const ChordRowLayout& layout)
{
    std::vector<RowSign> signs;
    if (layout.repeatSigns)
    {
        signs = {layout.repeatSigns->start, layout.repeatSigns->end};
    }
    if (layout.heldSign)
    {
        signs.push_back(*layout.heldSign);
    }
    return signs;
}

bool isInSignArea(const RowSign& sign, const float x, const float margin = 0.0f)
{
    return x >= sign.area.left - margin && x < sign.area.right() + margin;
}

progression::SegmentSource outsideSegmentSource(const RowSign& sign)
{
    return sign.kind == SignKind::RepeatStart ? progression::SegmentSource::PreviousSlot
                                              : progression::SegmentSource::NextSlot;
}

template <typename Matches> std::optional<RowSign> findRepeatSign(const ChordRowLayout& layout, const Matches& matches)
{
    if (!layout.repeatSigns)
    {
        return std::nullopt;
    }
    const auto signs = layout.repeatSigns->both();
    const auto found = std::ranges::find_if(signs, matches);
    return found == signs.end() ? std::nullopt : std::optional(*found);
}

std::optional<RowSign> signWithAreaAt(const ChordRowLayout& layout, const float x, const float margin = 0.0f)
{
    return findRepeatSign(layout, [x, margin](const RowSign& sign) { return isInSignArea(sign, x, margin); });
}

void placeSigns(ChordRowLayout& layout)
{
    const auto placeSign = [&layout](RowSign& sign) { sign.area.left = xAt(layout, sign.beats) - sign.area.width; };
    if (layout.repeatSigns)
    {
        placeSign(layout.repeatSigns->start);
        placeSign(layout.repeatSigns->end);
    }
    if (layout.heldSign)
    {
        placeSign(*layout.heldSign);
    }
}

RowSpan rowSpanBetween(const float left, const float right)
{
    return {.left = left, .width = right - left};
}

double lastBracketEndBeats(const session::Section& section)
{
    const auto& repeat = *section.repeat;
    const double repeatEndBeats = section.startBeatsOf(repeat.end());
    const double firstEndingLengthBeats = repeatEndBeats - section.startBeatsOf(repeat.bodyEnd());
    return std::min(repeatEndBeats + firstEndingLengthBeats, section.lengthBeats());
}

std::optional<EndingBrackets> endingBracketsOf(const ChordRowLayout& layout, const session::Section& section,
                                               const RowSign& endSign)
{
    if (!session::hasEndings(section))
    {
        return std::nullopt;
    }
    const auto& repeat = *section.repeat;
    const float firstLeft = xAtIndex(layout, repeat.bodyEnd());
    const float lastLeft = endSign.area.right();
    const float lastRight = xAt(layout, lastBracketEndBeats(section));
    return EndingBrackets{.first = rowSpanBetween(firstLeft, endSign.area.left),
                          .last =
                              lastRight > lastLeft ? std::optional(rowSpanBetween(lastLeft, lastRight)) : std::nullopt,
                          .firstEndingStartIndex = repeat.bodyEnd()};
}

RowSpan barSpanAround(const ChordRowLayout& layout, const double beats)
{
    return rowSpanBetween(xAt(layout, theory::barStartAt(layout.meter, beats).beats),
                          xAt(layout, theory::nextBarLine(layout.meter, beats)));
}

bool hasRepeatCountOrEndingLabelAt(const ChordRowLayout& layout, const progression::Repeat& repeat,
                                   const std::size_t index)
{
    if (index == repeat.end())
    {
        const bool hasLastEndingLabel = layout.endingBrackets && layout.endingBrackets->last;
        return hasLastEndingLabel || repeat.passCount > progression::kMinPassCount;
    }
    return index == repeat.bodyEnd();
}

RowSpan widerSideOf(const ChordRowLayout& layout, const RowSpan& bar, const std::size_t splitIndex)
{
    const auto leftSide = rowSpanBetween(bar.left, layout.blocks[splitIndex - 1].right());
    const auto rightSide = rowSpanBetween(xAtIndex(layout, splitIndex), bar.right());
    return leftSide.width > rightSide.width ? leftSide : rightSide;
}

std::vector<BarError> barErrorsOf(const ChordRowLayout& layout, const session::Section& section)
{
    std::vector<BarError> errors;
    if (!section.repeat)
    {
        return errors;
    }
    const auto& repeat = *section.repeat;
    for (const auto index : {repeat.startSlot, repeat.bodyEnd(), repeat.end()})
    {
        const auto barNumber = progression::enclosingBarNumberAt(section, layout.meter, index);
        if (!barNumber)
        {
            continue;
        }
        if (errors.empty() || errors.back().barNumber != *barNumber)
        {
            const auto barSpan = barSpanAround(layout, section.startBeatsOf(index));
            errors.push_back({.barNumber = *barNumber, .barSpan = barSpan, .iconCentre = barSpan.centre()});
        }
        if (hasRepeatCountOrEndingLabelAt(layout, repeat, index))
        {
            errors.back().iconCentre = widerSideOf(layout, errors.back().barSpan, index).centre();
        }
    }
    return errors;
}

ChordRowLayout layoutWithHeldSign(const session::Section& section, const theory::Meter& songMeter,
                                  const double gridStepBeats, const RowWidths widths, const float visibleWidth,
                                  const std::optional<RowSign>& heldSign)
{
    ChordRowLayout layout;
    layout.beatWidth = widths.beatWidth;
    layout.signWidth = widths.signWidth;
    layout.repeatSigns = repeatSignsOf(section, widths);
    layout.heldSign = heldSign;
    placeSigns(layout);
    double startBeats = 0.0;
    for (const auto& slot : section.slots)
    {
        layout.blocks.push_back({.left = xAt(layout, startBeats), .width = xOf(slot.lengthBeats, widths.beatWidth)});
        startBeats += slot.lengthBeats;
    }
    layout.sectionEnd = xAt(layout, startBeats);

    const float barAtEnd =
        xOf(progression::barLengthInBeatsAt(section, section.slots.size(), songMeter), widths.beatWidth);
    if (progression::canInsertBar(section, section.slots.size(), songMeter))
    {
        layout.addBlockButton = RowSpan{.left = layout.sectionEnd, .width = barAtEnd};
    }
    const float contentEnd = layout.addBlockButton ? layout.addBlockButton->right() : layout.sectionEnd;
    layout.width = std::max(visibleWidth, contentEnd + barAtEnd);
    layout.meter = session::sectionMeter(section, songMeter);
    layout.gridStepBeats = gridStepBeats;
    if (layout.repeatSigns)
    {
        layout.endingBrackets = endingBracketsOf(layout, section, layout.repeatSigns->end);
    }
    layout.barErrors = barErrorsOf(layout, section);
    return layout;
}

progression::SegmentSource sideOfSignAt(const ChordRowLayout& layout, const RowSign& sign, const float x)
{
    return x < drawnSignSpan(layout, sign).centre() ? progression::SegmentSource::PreviousSlot
                                                    : progression::SegmentSource::NextSlot;
}

bool firstEndingStartsAt(const ChordRowLayout& layout, const std::size_t index)
{
    return layout.endingBrackets && layout.endingBrackets->firstEndingStartIndex == index;
}

progression::SegmentSource segmentSourceAt(const ChordRowLayout& layout, const std::size_t index, const float x)
{
    if (const auto sign = signAt(layout, index))
    {
        return sideOfSignAt(layout, *sign, x);
    }
    return firstEndingStartsAt(layout, index) && x < xAtIndex(layout, index) ? progression::SegmentSource::PreviousSlot
                                                                             : progression::SegmentSource::NextSlot;
}

bool changesSection(const session::Section& section, const std::size_t from, const RowDrop drop,
                    const theory::Meter& songMeter)
{
    auto moved = section;
    return progression::moveSlot(moved, from, drop.index, songMeter, drop.segmentSource) && moved != section;
}

bool eitherIsRest(const session::Section& section, const std::size_t first, const std::size_t second)
{
    return progression::isRestAt(section, first) || progression::isRestAt(section, second);
}

float distanceToIndex(const ChordRowLayout& layout, const std::size_t index, const float x)
{
    return std::abs(xAtIndex(layout, index) - x);
}

std::size_t nearestIndex(const ChordRowLayout& layout, const std::size_t first, const std::size_t end, const float x)
{
    const auto distance = [&](const std::size_t index) { return distanceToIndex(layout, index, x); };
    return *std::ranges::min_element(std::views::iota(first, end), {}, distance);
}

struct InsertEdges
{
    float left = 0.0f;
    float right = 0.0f;
};

InsertEdges edgesAroundInsert(const ChordRowLayout& layout, const RowDrop drop, const InsertLineSizes& sizes)
{
    const auto sign = signAt(layout, drop.index);
    if (!sign)
    {
        const float x = xAtIndex(layout, drop.index);
        return {.left = x - sizes.blockInset, .right = x + sizes.blockInset};
    }
    const float glyphInset = signGlyphInset(layout.signWidth, sizes.signGlyphWidth);
    const auto drawn = drawnSignSpan(layout, *sign);
    if (drop.segmentSource == progression::SegmentSource::PreviousSlot)
    {
        return {.left = sign->area.left - sizes.blockInset, .right = drawn.left + glyphInset};
    }
    return {.left = drawn.right() - glyphInset, .right = drawn.right() + sizes.blockInset};
}

} // namespace

float signGlyphInset(const float signWidth, const float glyphWidth)
{
    return (signWidth - glyphWidth) / 2;
}

RowSpan drawnSignSpan(const ChordRowLayout& layout, const RowSign& sign)
{
    return {.left = sign.area.right() - layout.signWidth, .width = layout.signWidth};
}

SignPosition positionOf(const RowSign& sign)
{
    return {.kind = sign.kind, .index = sign.index};
}

float xAtIndex(const ChordRowLayout& layout, const std::size_t index)
{
    return index < layout.blocks.size() ? layout.blocks[index].left : layout.sectionEnd;
}

bool signReplacesLineAt(const ChordRowLayout& layout, const float x)
{
    return std::ranges::any_of(signsTakingSpace(layout),
                               [x](const RowSign& sign) { return math::almostEqual(sign.area.right(), x); });
}

bool endingBracketStartsAt(const ChordRowLayout& layout, const float x)
{
    if (!layout.endingBrackets)
    {
        return false;
    }
    const auto& brackets = *layout.endingBrackets;
    return math::almostEqual(brackets.first.left, x) || (brackets.last && math::almostEqual(brackets.last->left, x));
}

ChordRowLayout layoutChordRow(const session::Section& section, const theory::Meter& songMeter,
                              const double gridStepBeats, const RowWidths widths, const float visibleWidth)
{
    return layoutWithHeldSign(section, songMeter, gridStepBeats, widths, visibleWidth, std::nullopt);
}

ChordRowLayout layoutSignMove(const session::Section& section, const theory::Meter& songMeter,
                              const double gridStepBeats, const RowWidths widths, const float visibleWidth,
                              const SignPosition target)
{
    const auto signs = repeatSignsOf(section, widths);
    const bool signAlreadyThere = signs && std::ranges::contains(signs->both(), target, positionOf);
    const auto heldSign = signAlreadyThere ? std::nullopt : std::optional(rowSignAt(section, target, widths));
    auto layout = layoutWithHeldSign(section, songMeter, gridStepBeats, widths, visibleWidth, heldSign);
    const bool movesEndSign = layout.heldSign && target.kind == SignKind::RepeatEnd;
    if (!movesEndSign || !layout.endingBrackets)
    {
        return layout;
    }
    if (progression::movingRepeatEndRemovesEndings(section, target.index))
    {
        layout.endingBrackets->heldSignRemovesEndings = true;
        return layout;
    }
    auto withMovedEndSign = section;
    progression::moveRepeatEnd(withMovedEndSign, target.index);
    layout.endingBrackets = endingBracketsOf(layout, withMovedEndSign, *layout.heldSign);
    return layout;
}

double beatsAt(const ChordRowLayout& layout, const float x)
{
    float signWidths = 0.0f;
    for (const auto& sign : signsTakingSpace(layout))
    {
        if (isInSignArea(sign, x))
        {
            return sign.beats;
        }
        if (sign.area.right() <= x)
        {
            signWidths += sign.area.width;
        }
    }
    return (x - signWidths) / layout.beatWidth;
}

float xAt(const ChordRowLayout& layout, const double beats)
{
    float x = xOf(beats, layout.beatWidth);
    for (const auto& sign : signsTakingSpace(layout))
    {
        if (sign.beats <= beats + theory::kBeatTolerance)
        {
            x += sign.area.width;
        }
    }
    return x;
}

std::vector<RowLine> linesBetween(const ChordRowLayout& layout, const float left, const float right)
{
    const double from = std::max(0.0, beatsAt(layout, left));
    const double until = std::min(beatsAt(layout, right), beatsAt(layout, layout.width)) + theory::kBeatTolerance;
    std::vector<RowLine> lines;
    auto [bar, barStart] = theory::barStartAt(layout.meter, from);
    while (barStart <= until)
    {
        if (barStart >= from - theory::kBeatTolerance)
        {
            lines.push_back({.x = xAt(layout, barStart), .barNumber = bar});
        }
        const double nextBar = barStart + theory::barLengthInBeats(theory::signatureAt(layout.meter, barStart));
        addGridLinesInBar(lines, layout, barStart, from, std::min(until, nextBar - theory::kBeatTolerance));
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

float scrolledToPlayhead(const ChordRowLayout& layout, const double playheadBeats, const float viewWidth)
{
    const float playheadX = xAt(layout, playheadBeats);
    if (const auto playingSlot = blockAt(layout, playheadX))
    {
        const float blockLeft = layout.blocks[*playingSlot].left;
        if (playheadX < blockLeft + viewWidth)
        {
            return blockLeft;
        }
    }
    return playheadX;
}

namespace
{

std::optional<RowDrop> insertDropNear(const ChordRowLayout& layout, const float x, const float hitDistance)
{
    if (const auto sign = signWithAreaAt(layout, x, hitDistance))
    {
        return RowDrop{.kind = DropKind::Insert, .index = sign->index, .segmentSource = sideOfSignAt(layout, *sign, x)};
    }
    if (layout.blocks.size() < 2)
    {
        return std::nullopt;
    }
    const auto nearest = nearestIndex(layout, 1, layout.blocks.size(), x);
    if (distanceToIndex(layout, nearest, x) > hitDistance)
    {
        return std::nullopt;
    }
    return RowDrop{.kind = DropKind::Insert, .index = nearest, .segmentSource = segmentSourceAt(layout, nearest, x)};
}

} // namespace

std::optional<RowDrop> gapAt(const ChordRowLayout& layout, const session::Section& section, const float x,
                             const float hitDistance)
{
    const auto drop = insertDropNear(layout, x, hitDistance);
    return drop && progression::canInsertBar(section, drop->index, layout.meter) ? drop : std::nullopt;
}

std::optional<RowSign> signAt(const ChordRowLayout& layout, const std::size_t index)
{
    return findRepeatSign(layout, [index](const RowSign& sign) { return sign.index == index; });
}

std::optional<RowSpan> repeatCountSpan(const ChordRowLayout& layout, const float countWidth, const float maxRightOffset)
{
    if (!layout.repeatSigns)
    {
        return std::nullopt;
    }
    const auto& area = layout.repeatSigns->end.area;
    const float centredLeft = area.left + (area.width - countWidth) / 2;
    const float maxLeft = area.right() + maxRightOffset - countWidth;
    return RowSpan{.left = std::min(centredLeft, maxLeft), .width = countWidth};
}

RowDrop insertDropAt(const ChordRowLayout& layout, const float x)
{
    if (const auto sign = signWithAreaAt(layout, x))
    {
        return {.kind = DropKind::Insert, .index = sign->index, .segmentSource = outsideSegmentSource(*sign)};
    }
    const auto index = nearestIndex(layout, 0, layout.blocks.size() + 1, x);
    return {.kind = DropKind::Insert, .index = index, .segmentSource = segmentSourceAt(layout, index, x)};
}

InsertLine insertLineAt(const ChordRowLayout& layout, const RowDrop drop, const InsertLineSizes& sizes)
{
    const auto [left, right] = edgesAroundInsert(layout, drop, sizes);
    const float extra = std::max(0.0f, 2 * sizes.gap + sizes.lineWidth - (right - left));
    const float leftShift = std::floor(extra / 2);
    const float rightShift = extra - leftShift;
    return {.centre = (left - leftShift + right + rightShift) / 2, .leftShift = leftShift, .rightShift = rightShift};
}

RowDrop replaceOrInsertDropAt(const ChordRowLayout& layout, const session::Section& section, const float x)
{
    if (const auto block = blockAt(layout, x); block && isReplaceDropAt(layout, section, *block, x))
    {
        return {.kind = DropKind::Replace, .index = *block};
    }
    return insertDropAt(layout, x);
}

std::optional<RowDrop> draggedSlotDropAt(const ChordRowLayout& layout, const session::Section& section,
                                         const std::size_t from, const float x, const bool copying)
{
    const auto drop = replaceOrInsertDropAt(layout, section, x);
    if (drop == RowDrop{.kind = DropKind::Replace, .index = from})
    {
        return std::nullopt;
    }
    if (copying || (drop.kind == DropKind::Replace && eitherIsRest(section, from, drop.index)))
    {
        return drop;
    }
    const auto insertUnderPointer = insertDropAt(layout, x);
    const std::array dragged{from};
    const auto point = progression::insertPointForMove(
        section, dragged, {.index = insertUnderPointer.index, .segmentSource = insertUnderPointer.segmentSource});
    const RowDrop target{.kind = DropKind::Insert, .index = point.index, .segmentSource = point.segmentSource};
    const bool rejected = !progression::staysInSameSegment(section, dragged, insertUnderPointer.index,
                                                           insertUnderPointer.segmentSource) &&
                          !progression::canInsertSlotsFrom(section, dragged, false, layout.meter);
    const bool staysInPlace = !rejected && progression::isIndexNextToMovedSlot(section, from, target.index) &&
                              !changesSection(section, from, target, layout.meter);
    return staysInPlace ? std::nullopt : std::optional(target);
}

std::size_t indexAfterDrop(const std::size_t index, const std::span<const std::size_t> erased,
                           const std::size_t firstDropped, const std::size_t droppedCount)
{
    const std::size_t afterErasing = progression::indexAfterErasing(index, erased);
    return afterErasing >= firstDropped ? afterErasing + droppedCount : afterErasing;
}

bool isEdge(const RowHitKind hit)
{
    return hit == RowHitKind::StartEdge || hit == RowHitKind::EndEdge;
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

RowHit hitAt(const ChordRowLayout& layout, const session::Section& section, const float x, const RowArea area,
             const std::vector<std::size_t>& selected, const RowHitDistances hitDistances)
{
    if (area == RowArea::Ruler)
    {
        if (const auto gap = gapAt(layout, section, x, hitDistances.insertButton))
        {
            return {.kind = RowHitKind::Gap, .index = gap->index};
        }
        return {};
    }
    if (const auto sign = signWithAreaAt(layout, x))
    {
        return {.kind = RowHitKind::Sign, .index = sign->index};
    }
    if (const auto edge = selectedChordEdgeAt(layout, selected, x, hitDistances.edge))
    {
        return *edge;
    }
    if (const auto block = blockAt(layout, x))
    {
        return {.kind = RowHitKind::Block, .index = *block};
    }
    if (layout.addBlockButton && layout.addBlockButton->contains(x))
    {
        return {.kind = RowHitKind::AddBlockButton, .index = layout.blocks.size()};
    }
    return {};
}

std::vector<RowSpan> draggedSpans(const ChordRowLayout& layout, const std::span<const std::size_t> dragged,
                                  const std::size_t pressedSlot)
{
    const auto pressedPosition = static_cast<std::size_t>(std::ranges::find(dragged, pressedSlot) - dragged.begin());
    std::vector<RowSpan> spans(dragged.size());
    float left = layout.blocks[pressedSlot].left;
    for (std::size_t position = pressedPosition; position < dragged.size(); ++position)
    {
        const float width = layout.blocks[dragged[position]].width;
        spans[position] = {.left = left, .width = width};
        left += width;
    }
    left = layout.blocks[pressedSlot].left;
    for (std::size_t position = pressedPosition; position-- > 0;)
    {
        const float width = layout.blocks[dragged[position]].width;
        left -= width;
        spans[position] = {.left = left, .width = width};
    }
    return spans;
}

} // namespace guitarcomposer::plugin
