// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/session/Section.h"
#include "engine/theory/time/Meter.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace guitarcomposer::plugin
{

struct RowSpan
{
    float left = 0.0f;
    float width = 0.0f;

    [[nodiscard]] float right() const { return left + width; }
    [[nodiscard]] float centre() const { return left + width / 2; }
    [[nodiscard]] bool contains(const float x) const { return x >= left && x < right(); }
};

struct RowLine
{
    float x = 0.0f;
    /// Counted from 1. Empty on grid lines.
    std::optional<std::int32_t> barNumber;
};

enum class SignKind : std::uint8_t
{
    RepeatStart,
    RepeatEnd
};

struct SignPosition
{
    SignKind kind = SignKind::RepeatStart;
    std::size_t index = 0;

    bool operator==(const SignPosition&) const = default;
};

/// A sign takes space before the beat it stands at and no time.
struct RowSign
{
    SignKind kind = SignKind::RepeatStart;
    double beats = 0.0;
    RowSpan area;
    std::size_t index = 0;
};

struct RepeatSigns
{
    RowSign start;
    RowSign end;

    [[nodiscard]] std::array<RowSign, 2> both() const { return {start, end}; }
};

struct EndingBrackets
{
    RowSpan first;
    std::optional<RowSpan> last;
    std::size_t firstEndingStartIndex = 0;
    bool heldSignRemovesEndings = false;
};

struct BarError
{
    std::int32_t barNumber = 0;
    RowSpan barSpan;
    float iconCentre = 0.0f;
};

struct ChordRowLayout
{
    float beatWidth = 0.0f;
    /// A sign is drawn this wide at the end of its area.
    float signWidth = 0.0f;
    std::optional<RepeatSigns> repeatSigns;
    std::optional<EndingBrackets> endingBrackets;
    std::vector<BarError> barErrors;
    /// Takes space at the bar line the dragged sign would move to.
    std::optional<RowSign> heldSign;
    std::vector<RowSpan> blocks;
    std::optional<RowSpan> addBlockButton;
    float sectionEnd = 0.0f;
    float width = 0.0f;
    theory::Meter meter;
    double gridStepBeats = 0.0;
};

enum class RowHitKind : std::uint8_t
{
    None,
    Block,
    StartEdge,
    EndEdge,
    Gap,
    AddBlockButton,
    Sign
};

struct RowHit
{
    RowHitKind kind = RowHitKind::None;
    std::size_t index = 0;

    bool operator==(const RowHit&) const = default;
};

enum class DropKind : std::uint8_t
{
    Replace,
    Insert
};

struct RowDrop
{
    DropKind kind = DropKind::Insert;
    std::size_t index = 0;
    /// Which side of a sign at RowDrop::index an insert goes on
    progression::SegmentSource segmentSource = progression::SegmentSource::NextSlot;

    bool operator==(const RowDrop&) const = default;
};

enum class RowArea : std::uint8_t
{
    Ruler,
    Lane
};

enum class RowEdge : std::uint8_t
{
    Start,
    End
};

struct RowHitDistances
{
    float insertButton = 0.0f;
    float edge = 0.0f;
};

struct InsertLineSizes
{
    float lineWidth = 0.0f;
    float gap = 0.0f;
    float blockInset = 0.0f;
    float signGlyphWidth = 0.0f;
};

/// The shifts are how far the neighbours on each side move away from the line.
struct InsertLine
{
    float centre = 0.0f;
    float leftShift = 0.0f;
    float rightShift = 0.0f;
};

struct RowWidths
{
    float beatWidth = 0.0f;
    float signWidth = 0.0f;
    float bracketedEndSignAreaMinWidth = 0.0f;
};

ChordRowLayout layoutChordRow(const session::Section& section, const theory::Meter& songMeter, double gridStepBeats,
                              RowWidths widths, float visibleWidth);
/// The sign's old place keeps its area.
/// The ending brackets stay where they are when the move removes the endings.
ChordRowLayout layoutSignMove(const session::Section& section, const session::Section& sectionAfterMove,
                              const theory::Meter& songMeter, double gridStepBeats, RowWidths widths,
                              float visibleWidth, SignPosition target);
double beatsAt(const ChordRowLayout& layout, float x);
float xAt(const ChordRowLayout& layout, double beats);
/// In x order
std::vector<RowLine> linesBetween(const ChordRowLayout& layout, float left, float right);
float signGlyphInset(float signWidth, float glyphWidth);
RowSpan drawnSignSpan(const ChordRowLayout& layout, const RowSign& sign);
SignPosition positionOf(const RowSign& sign);
float xAtIndex(const ChordRowLayout& layout, std::size_t index);
/// A sign stands in for the bar line right after its area.
bool signReplacesLineAt(const ChordRowLayout& layout, float x);
bool endingBracketStartsAt(const ChordRowLayout& layout, float x);
std::optional<std::size_t> blockAt(const ChordRowLayout& layout, float x);
/// Returns the view's new left edge.
float scrolledToPlayhead(const ChordRowLayout& layout, double playheadBeats, float viewWidth);
/// Left of a repeat sign's centre, the insert goes before the sign.
std::optional<RowDrop> gapAt(const ChordRowLayout& layout, const session::Section& section, float x, float hitDistance);
std::optional<RowSign> signAt(const ChordRowLayout& layout, std::size_t index);
/// The count ends at most \p maxRightOffset past the end sign's area, so a wide count grows to the left.
std::optional<RowSpan> repeatCountSpan(const ChordRowLayout& layout, float countWidth, float maxRightOffset);
/// A drop on a sign's area goes outside the repeat.
/// A drop on a chord's edge next to a sign goes on that chord's side.
RowDrop insertDropAt(const ChordRowLayout& layout, float x);
progression::InsertPoint insertPointOf(RowDrop drop);
InsertLine insertLineAt(const ChordRowLayout& layout, RowDrop drop, const InsertLineSizes& sizes);
RowDrop replaceOrInsertDropAt(const ChordRowLayout& layout, const session::Section& section, float x);
std::optional<RowDrop> movedSlotsDropAt(const ChordRowLayout& layout, const session::Section& section,
                                        std::span<const std::size_t> moved, float x);
std::optional<RowDrop> draggedSlotDropAt(const ChordRowLayout& layout, const session::Section& section,
                                         std::size_t from, float x, bool copying);
bool isEdge(RowHitKind hit);
float leftInsideRow(float left, float width, float rowWidth);
float lengthLabelLeft(const RowSpan& block, RowEdge dragged, float labelWidth, float rowWidth);
/// \p dragged must contain \p pressedSlot.
std::vector<RowSpan> draggedSpans(const ChordRowLayout& layout, std::span<const std::size_t> dragged,
                                  std::size_t pressedSlot);
/// \p selected is sorted ascending.
RowHit hitAt(const ChordRowLayout& layout, const session::Section& section, float x, RowArea area,
             const std::vector<std::size_t>& selected, RowHitDistances hitDistances);

} // namespace guitarcomposer::plugin
