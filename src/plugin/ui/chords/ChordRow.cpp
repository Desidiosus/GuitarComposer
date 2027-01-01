// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/ChordRow.h"

#include "engine/progression/Slots.h"
#include "engine/theory/time/Beats.h"
#include "plugin/ScrollRange.h"
#include "plugin/chords/ChordPlacement.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/chords/ChordRowHint.h"
#include "plugin/ui/chords/ChordRowStyle.h"
#include "plugin/ui/chords/SelectModifiers.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <string>
#include <tuple>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kRowHint =
    "Click a chord to hear it. Ctrl+click or Shift+click to select more. Press Enter or "
    "right-click to type a new one. Drag to move it. Alt-drag to copy it or replace another chord.";
constexpr auto kMultipleSelectedHint = "Ctrl+click a chord to add or remove it. "
                                       "Shift+click selects the chords up to it. "
                                       "Right-click for what you can do with them.";
constexpr auto kEditingRowHint = "Click a chord to edit its shape. Press Enter to type a new one. "
                                 "Drag to move it. Alt-drag to copy it or replace another chord.";
constexpr auto kMultipleDraggedHint = "Drop them to move them here. Hold Alt to copy them.";
constexpr auto kMultipleDraggedInPlaceHint = "Hold Alt to copy them.";
constexpr auto kAddHint = "Click to add a bar of rest. Press Enter to type a chord into it.";
constexpr auto kEndEdgeHint = "Drag to change how long the chord lasts.";
constexpr auto kMultipleEndEdgeHint = "Drag to make them all longer or shorter by the same amount.";
constexpr auto kStartEdgeHint = "Drag to change where the chord starts. The chord before it gets longer or shorter.";
constexpr auto kTypingHint =
    "Type a chord, like Am7 or D/F♯. Press Enter or click anywhere to keep it, or Tab to go on to the next one.";

constexpr float kPlayheadHeadWidth = 10.0f;
constexpr float kPlayheadHeadHeight = 7.0f;
constexpr float kInsertButtonMinScale = 1.1f;
constexpr std::int32_t kAutoScrollEdge = 30;

float leftInside(const juce::Component& component, const float centreX, const float width)
{
    return leftInsideRow(centreX - width / 2, width, static_cast<float>(component.getWidth()));
}

RowSpan viewSpan(const juce::Viewport& viewport)
{
    return {.left = static_cast<float>(viewport.getViewPositionX()),
            .width = static_cast<float>(viewport.getViewWidth())};
}

void setViewLeft(juce::Viewport& viewport, const float left)
{
    viewport.setViewPosition(static_cast<std::int32_t>(std::floor(left)), viewport.getViewPositionY());
}

RowDrop insertAt(const std::size_t index)
{
    return {.kind = DropKind::Insert, .index = index};
}

Hint multipleHint(const std::size_t count, const char* text)
{
    return {.label = chordsLabel(count), .text = text};
}

Hint hoverHint(const RowHit& hit, const std::vector<SlotText>& slotTexts, const ChordSelection& selection,
               const char* rowHint)
{
    switch (hit.kind)
    {
    case RowHitKind::Gap:
    case RowHitKind::AddBlockButton:
        return {.label = kHintLabel, .text = kAddHint};
    case RowHitKind::StartEdge:
        return {.label = kHintLabel, .text = kStartEdgeHint};
    case RowHitKind::EndEdge:
        if (selection.isInMultiSelection(hit.index))
        {
            return multipleHint(selection.size(), kMultipleEndEdgeHint);
        }
        return {.label = kHintLabel, .text = kEndEdgeHint};
    case RowHitKind::Block:
        if (selection.isInMultiSelection(hit.index))
        {
            return multipleHint(selection.size(), kMultipleSelectedHint);
        }
        if (hit.index < slotTexts.size())
        {
            return {.label = textOf(slotTexts[hit.index].label), .text = rowHint};
        }
        break;
    case RowHitKind::Sign:
    case RowHitKind::None:
        break;
    }
    return {.label = kHintLabel, .text = rowHint};
}

bool isOnBlock(const RowHitKind hit)
{
    return hit == RowHitKind::Block || isEdge(hit);
}

bool isSelectionStepKey(const juce::KeyPress& key)
{
    const auto code = key.getKeyCode();
    const bool arrow = code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey;
    return arrow && !key.getModifiers().withoutFlags(juce::ModifierKeys::shiftModifier).isAnyModifierKeyDown();
}

std::size_t steppedSlot(const std::optional<std::size_t> focus, const bool towardsEnd, const std::size_t count)
{
    if (!focus)
    {
        return towardsEnd ? 0 : count - 1;
    }
    if (towardsEnd)
    {
        return std::min(*focus + 1, count - 1);
    }
    return *focus > 0 ? *focus - 1 : 0;
}

} // namespace

ChordRow::ChordRow(Callbacks callbacks)
    : callbacks_(std::move(callbacks)), field_({.onCommit = callbacks_.onCommit,
                                                .typingProblem = callbacks_.typingProblem,
                                                .onTab = [this](const std::size_t index) { typeNext(index); },
                                                .onFinish = [this] { grabKeyboardFocus(); }}),
      repeatCount_({.onOpen = callbacks_.repeatCount.onOpen,
                    .onPassCountChange = callbacks_.repeatCount.onPassCountChange,
                    .onClose = [this]
                    {
                        layOutRepeatCount();
                        if (callbacks_.repeatCount.onClose)
                        {
                            callbacks_.repeatCount.onClose();
                        }
                    }})
{
    setWantsKeyboardFocus(true);
    setHint(*this, {.label = kHintLabel, .text = kRowHint});
    setHint(field_, {.label = kHintLabel, .text = textOf(kTypingHint)});
    addChildComponent(field_);
    addChildComponent(repeatCount_);
}

ChordRow::~ChordRow()
{
    repeatCount_.closePopup();
}

void ChordRow::setModel(ChordRowModel model, const std::optional<progression::SlotRange> slotsToSelect)
{
    const bool labelsChanged =
        !std::ranges::equal(model.slotTexts, model_.slotTexts, {}, &SlotText::label, &SlotText::label);
    const bool sectionChanged = model.section != model_.section;
    const bool otherSection = model.section.id != model_.section.id;
    const bool textsChanged = model.slotTexts != model_.slotTexts;
    const bool dragNeedsSameSection = drag_.kind != DragKind::None && !isResizing();
    if ((sectionChanged || otherSection) && dragNeedsSameSection)
    {
        cancelDrag();
    }
    model_ = std::move(model);
    if (const auto& repeat = model_.section.repeat)
    {
        repeatCount_.setPassCount(repeat->passCount);
    }
    if (textsChanged)
    {
        shapeBlockTexts();
    }
    if (otherSection)
    {
        field_.close();
        select(std::nullopt);
        playheadFollower_ = {};
    }
    if (slotsToSelect)
    {
        selectRange(slotsToSelect->first, slotsToSelect->count);
    }
    clampSelectionToSlots();
    if (labelsChanged)
    {
        field_.closeUnlessCommitting();
    }
    if (const auto index = field_.index(); index && !canType(*index))
    {
        field_.close();
    }
    relayout();
    refreshHover();
    showHint();
}

void ChordRow::finishTyping()
{
    field_.commitQuietly();
}

void ChordRow::setVisibleWidth(const std::int32_t width)
{
    if (width == visibleWidth_)
    {
        return;
    }
    visibleWidth_ = width;
    relayout();
}

void ChordRow::lookAndFeelChanged()
{
    shapeBlockTexts();
    relayout();
}

// A long section repeats a few chord names, so each name is shaped once.
void ChordRow::shapeBlockTexts()
{
    std::map<std::tuple<std::string, theory::NumeralText, bool>, BlockText> shapedTexts;
    blockTexts_.clear();
    blockTexts_.reserve(model_.slotTexts.size());
    for (std::size_t slot = 0; slot < model_.slotTexts.size(); ++slot)
    {
        const auto& texts = model_.slotTexts[slot];
        const bool rest = !model_.section.slots[slot].chord;
        const auto [entry, isNew] = shapedTexts.try_emplace({texts.label, texts.numeral, rest});
        if (isNew)
        {
            entry->second = shapedText(texts, rest);
        }
        blockTexts_.push_back(entry->second);
    }
}

ChordRow::BlockText ChordRow::shapedText(const SlotText& texts, const bool rest) const
{
    const auto name = textOf(texts.label);
    const auto numeral = texts.numeral.empty() ? ShapedNumeral{} : ShapedNumeral(texts.numeral, numeralFont(*this));
    BlockTextWidths widths{.numeral = numeral.width()};
    for (const auto size : kNameSizes)
    {
        widths.name[std::to_underlying(size)] =
            juce::GlyphArrangement::getStringWidth(blockNameFont(*this, size, rest), name);
    }
    return {.name = name, .rest = rest, .widths = widths, .numeral = numeral};
}

BlockSizes ChordRow::blockSizes(const juce::Rectangle<float> block) const
{
    const BlockPaddings paddings{.bar = scaledLength(*this, Metrics::kChordBlockPadding),
                                 .halfBar = scaledLength(*this, Metrics::kChordBlockHalfBarPadding),
                                 .beat = scaledLength(*this, Metrics::kChordBlockBeatPadding)};
    return {.blockWidth = block.getWidth(),
            .sidePadding = blockSidePadding(block.getWidth(), layout_.beatWidth, paddings),
            .rotatedLength = block.getHeight() - 2 * scaledLength(*this, Metrics::kChordBlockRotatedPadding),
            .narrowWidth = scaledLength(*this, Metrics::kChordBlockNarrowWidth),
            .nameMinWidth = scaledLength(*this, Metrics::kChordBlockNameMinWidth)};
}

void ChordRow::relayout()
{
    layout_ = layoutOf(model_.section);
    updatePreview();
    updateIncomingPreview();
    updateSize();
    if (const auto index = field_.index())
    {
        field_.setGeometry(fieldGeometry(*index));
    }
    layOutRepeatCount();
    repaint();
}

void ChordRow::updateSize()
{
    const float width = incoming_.preview ? std::max(layout_.width, incoming_.preview->layout.width) : layout_.width;
    setSize(static_cast<std::int32_t>(std::ceil(width)), preferredHeight());
}

std::int32_t ChordRow::minWidth() const
{
    // A narrower row can scroll the view, which moves the dragged edge away from the mouse.
    return isResizing() ? std::max(visibleWidth_, getWidth()) : visibleWidth_;
}

ChordRowLayout ChordRow::layoutOf(const session::Section& section) const
{
    return layoutChordRow(section, model_.songMeter, gridStepBeats(), rowWidths(), static_cast<float>(minWidth()));
}

RowWidths ChordRow::rowWidths() const
{
    const float repeatCountOutset = kBlockInset - kRepeatCountBracketGap;
    return {.beatWidth = scaledLength(*this, Metrics::kChordRowBeatWidth),
            .signWidth = scaledLength(*this, Metrics::kRepeatSignWidth),
            .bracketedEndSignAreaMinWidth = static_cast<float>(repeatCount_.preferredWidth()) - 2 * repeatCountOutset};
}

double ChordRow::gridStepBeats() const
{
    return plugin::gridStepBeats(model_.grid);
}

std::int32_t ChordRow::preferredHeight() const
{
    return scaledToFont(*this, Metrics::kChordRowRulerHeight) + scaledToFont(*this, Metrics::kChordBlockHeight);
}

float ChordRow::rulerHeight() const
{
    return scaledLength(*this, Metrics::kChordRowRulerHeight);
}

RowArea ChordRow::areaAt(const float y) const
{
    return y < rulerHeight() ? RowArea::Ruler : RowArea::Lane;
}

juce::Rectangle<float> ChordRow::rulerArea() const
{
    return getLocalBounds().toFloat().withHeight(rulerHeight());
}

juce::Rectangle<float> ChordRow::laneArea() const
{
    return getLocalBounds().toFloat().withTrimmedTop(rulerHeight());
}

juce::Rectangle<float> ChordRow::spanBounds(const RowSpan& span) const
{
    return laneArea().withX(span.left).withWidth(span.width).reduced(kBlockInset);
}

juce::Rectangle<float> ChordRow::signBounds(const RowSign& sign) const
{
    const auto drawn = drawnSignSpan(layout_, sign);
    return laneArea().withX(drawn.left).withWidth(drawn.width);
}

juce::Rectangle<float> ChordRow::blockBounds(const std::size_t slot) const
{
    return openedForInsert(spanBounds(layout_.blocks[slot]), slot);
}

juce::Rectangle<float> ChordRow::openedForInsert(juce::Rectangle<float> area, const std::size_t index) const
{
    const auto drop = openedGapDrop();
    if (!drop)
    {
        return area;
    }
    if (index + 1 == drop->index)
    {
        area.removeFromRight(insertLine(*drop).leftShift);
    }
    else if (index == drop->index)
    {
        area.removeFromLeft(insertLine(*drop).rightShift);
    }
    return area;
}

juce::Rectangle<float> ChordRow::addBlockButtonBounds(const ChordRowLayout& layout) const
{
    return layout.addBlockButton ? openedForInsert(spanBounds(*layout.addBlockButton), layout.blocks.size())
                                 : juce::Rectangle<float>{};
}

float ChordRow::insertButtonScale() const
{
    return std::max(fontScaleOf(*this), kInsertButtonMinScale);
}

float ChordRow::insertButtonSize() const
{
    return std::round(static_cast<float>(Metrics::kInsertButtonSize) * insertButtonScale());
}

juce::Rectangle<float> ChordRow::insertButtonBoundsAt(const float x) const
{
    const auto size = insertButtonSize();
    return juce::Rectangle(size, size).withPosition(leftInside(*this, x, size), rulerArea().getCentreY() - size / 2);
}

ChordRow::Hover ChordRow::hoverAt(const juce::Point<float> position) const
{
    if (!getLocalBounds().toFloat().contains(position))
    {
        return {};
    }
    const RowHitDistances hitDistances{.insertButton = insertButtonSize() / 2,
                                       .edge = scaledLength(*this, Metrics::kEdgeHitDistance)};
    const auto hit = hitAt(layout_, model_.section, position.x, areaAt(position.y), selection_.indices(), hitDistances);
    if (editingChord_)
    {
        return isOnBlock(hit.kind) && hasChordAt(hit.index) ? Hover{.hit = hit, .insertDrop = std::nullopt} : Hover{};
    }
    if (hit.kind == RowHitKind::Sign)
    {
        return {.hit = hit, .insertDrop = std::nullopt};
    }
    const auto gapDistance = hit.kind == RowHitKind::Gap ? hitDistances.insertButton
                                                         : scaledLength(*this, Metrics::kInsertButtonDisplayDistance);
    return {.hit = hit, .insertDrop = gapAt(layout_, model_.section, position.x, gapDistance)};
}

void ChordRow::refreshHover()
{
    if (hover_.incomingDrag != IncomingDrag::None)
    {
        if (isDragAndDropActiveIn(*this))
        {
            setIncomingDragX(static_cast<float>(getMouseXYRelative().x));
        }
        else
        {
            endIncomingDrag();
        }
    }
    else if (drag_.kind == DragKind::None && isMouseOver() && !isCurrentlyBlockedByAnotherModalComponent())
    {
        setHover(hoverAt(getMouseXYRelative().toFloat()));
    }
    else
    {
        setHover({});
    }
}

void ChordRow::setHover(const Hover& hover)
{
    if (hover == hover_)
    {
        return;
    }
    const auto hoveredBefore = hoveredChord();
    hover_ = hover;
    showHint();
    updateCursor();
    layOutRepeatCount();
    repaint();
    if (hoveredChord() != hoveredBefore)
    {
        callbacks_.onHoveredChordChange();
    }
}

std::optional<progression::Chord> ChordRow::hoveredChord() const
{
    const auto [kind, index] = hover_.hit;
    const bool hoversChord = hover_.incomingDrag == IncomingDrag::None && isOnBlock(kind) && hasChordAt(index);
    return hoversChord ? model_.section.slots[index].chord : std::nullopt;
}

bool ChordRow::isResizing() const
{
    return drag_.kind == DragKind::ResizeStartEdge || drag_.kind == DragKind::ResizeEndEdge;
}

void ChordRow::updateCursor()
{
    if (drag_.copying)
    {
        setMouseCursor(juce::MouseCursor::CopyingCursor);
        return;
    }
    if (currentSignDrag() != nullptr)
    {
        setMouseCursor(juce::MouseCursor::DraggingHandCursor);
        return;
    }
    const bool resize = isResizing() || isEdge(hover_.hit.kind);
    setMouseCursor(resize ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
}

void ChordRow::showHint()
{
    if (const auto hint = signHint())
    {
        setHint(*this, *hint);
        return;
    }
    if (const auto hint = signDropHint())
    {
        setHint(*this, *hint);
        return;
    }
    if (drag_.kind == DragKind::Move && drag_.isMultiple())
    {
        setHint(*this,
                multipleHint(drag_.dragged.size(), drag_.drop ? kMultipleDraggedHint : kMultipleDraggedInPlaceHint));
        return;
    }
    const bool hasIncomingDrag = hover_.incomingDrag != IncomingDrag::None;
    setHint(*this, hoverHint(hasIncomingDrag ? RowHit{} : hover_.hit, model_.slotTexts, selection_,
                             editingChord_ ? kEditingRowHint : kRowHint));
}

void ChordRow::select(const std::optional<std::size_t> slot)
{
    changeSelection(
        [slot](ChordSelection& selection)
        {
            if (slot)
            {
                selection.selectOnly(*slot);
            }
            else
            {
                selection.clear();
            }
        });
}

void ChordRow::clearSelection()
{
    select(std::nullopt);
}

void ChordRow::select(const std::size_t slot, const SelectMode mode)
{
    changeSelection([slot, mode](ChordSelection& selection) { selection.select(slot, mode); });
}

void ChordRow::selectRange(const std::size_t first, const std::size_t count)
{
    changeSelection([first, count](ChordSelection& selection) { selection.selectRange(first, count); });
}

void ChordRow::changeSelection(const std::function<void(ChordSelection&)>& change)
{
    const auto before = selection_;
    change(selection_);
    if (selection_ != before)
    {
        repaint();
        showHint();
        if (callbacks_.onSelectionChange)
        {
            callbacks_.onSelectionChange();
        }
    }
    if (selection_.single() != before.single() && callbacks_.onSelect)
    {
        callbacks_.onSelect(selection_.single());
    }
}

void ChordRow::selectAndAudition(const std::size_t slot)
{
    select(slot);
    if (hasChordAt(slot))
    {
        callbacks_.onAudition(slot);
    }
}

void ChordRow::addAndSelectRest(const RowDrop drop)
{
    if (callbacks_.onAddRest(drop))
    {
        select(drop.index);
    }
}

void ChordRow::setEditingChord(const bool editing)
{
    editingChord_ = editing;
    refreshHover();
    showHint();
    repaint();
}

void ChordRow::selectAndScrollTo(const progression::SlotRange range)
{
    selectRange(range.first, range.count);
    scrollBlockIntoView(range.first);
}

void ChordRow::scrollBlockIntoView(const std::size_t slot) const
{
    scrollIntoView(blockBounds(slot));
}

void ChordRow::scrollAddedIntoView(const progression::SlotRange added) const
{
    if (!playing_)
    {
        scrollIntoView(blockBounds(added.first).getUnion(blockBounds(added.end() - 1)));
    }
}

void ChordRow::scrollIntoView(const juce::Rectangle<float> area) const
{
    auto* viewport = findParentComponentOfClass<juce::Viewport>();
    if (viewport == nullptr)
    {
        return;
    }
    const auto roundedArea = area.getSmallestIntegerContainer().toFloat();
    const auto view = viewSpan(*viewport);
    setViewLeft(*viewport,
                scrolledIntoView(view.left, view.width, {.left = roundedArea.getX(), .right = roundedArea.getRight()}));
}

bool ChordRow::isDraggingOrTyping()
{
    return drag_.kind != DragKind::None || hover_.incomingDrag != IncomingDrag::None || isDragAndDropActiveIn(*this) ||
           field_.index();
}

void ChordRow::followPlayhead()
{
    if (!playheadBeats_)
    {
        playheadFollower_ = {};
        return;
    }
    if (isDraggingOrTyping())
    {
        playheadFollower_.pause();
        return;
    }
    if (auto* viewport = findParentComponentOfClass<juce::Viewport>())
    {
        setViewLeft(*viewport, playheadFollower_.update(drawnLayout(), *playheadBeats_, viewSpan(*viewport)));
    }
}

// When the row gets shorter, the view can move without the user scrolling.
void ChordRow::resized()
{
    playheadFollower_.pause();
}

void ChordRow::mouseMove(const juce::MouseEvent& event)
{
    if (drag_.kind == DragKind::None)
    {
        setHover(hoverAt(event.position));
    }
}

void ChordRow::mouseExit(const juce::MouseEvent&)
{
    setHover({});
}

void ChordRow::mouseDown(const juce::MouseEvent& event)
{
    // On a touch screen, another finger can press the row during a resize.
    if (isResizing())
    {
        finishDrag(resetDrag());
        return;
    }
    field_.commitQuietly();
    grabKeyboardFocus();
    const auto hover = hoverAt(event.position);
    const auto [kind, index] = hover.hit;
    if (event.mods.isPopupMenu())
    {
        if (isOnBlock(kind))
        {
            if (!selection_.contains(index))
            {
                select(index);
            }
            showBlockMenu();
        }
        else if (!editingChord_ && (kind == RowHitKind::AddBlockButton || kind == RowHitKind::None))
        {
            clearSelection();
        }
        return;
    }
    if (selectWithModifiers(event))
    {
        return;
    }
    switch (kind)
    {
    case RowHitKind::Gap:
        if (const auto& drop = hover.insertDrop)
        {
            addAndSelectRest(*drop);
        }
        return;
    case RowHitKind::StartEdge:
    case RowHitKind::EndEdge:
        pressEdge(hover.hit, event.position.x);
        return;
    case RowHitKind::Block:
        pressBlock(index, event.position.x);
        return;
    case RowHitKind::Sign:
        if (!playing_)
        {
            pressSign(index, event.position.x);
        }
        return;
    case RowHitKind::AddBlockButton:
    case RowHitKind::None:
        if (!editingChord_)
        {
            pressEmptyArea(event);
        }
        return;
    }
}

bool ChordRow::selectWithModifiers(const juce::MouseEvent& event)
{
    const auto mode = selectModeOf(event.mods);
    if (editingChord_ || mode == SelectMode::Only)
    {
        return false;
    }
    const auto block = laneArea().contains(event.position) ? blockAt(layout_, event.position.x) : std::nullopt;
    if (!block)
    {
        return false;
    }
    select(*block, mode);
    return true;
}

std::vector<std::size_t> ChordRow::draggedSlotsFor(const std::size_t pressedSlot) const
{
    return selection_.isInMultiSelection(pressedSlot) ? selection_.indices() : std::vector{pressedSlot};
}

void ChordRow::pressBlock(const std::size_t slot, const float mouseDownX)
{
    // Selecting can cancel a pending edit, and that change to the section would cancel the drag.
    if (!selection_.isInMultiSelection(slot))
    {
        selectAndAudition(slot);
    }
    drag_ = {
        .kind = DragKind::Pressed, .pressedSlot = slot, .mouseDownX = mouseDownX, .dragged = draggedSlotsFor(slot)};
    beginDragAutoRepeat(Metrics::kAutoScrollMilliseconds);
}

void ChordRow::pressEdge(const RowHit& edge, const float mouseDownX)
{
    const bool isStartEdge = edge.kind == RowHitKind::StartEdge;
    drag_ = {.kind = isStartEdge ? DragKind::ResizeStartEdge : DragKind::ResizeEndEdge,
             .pressedSlot = edge.index,
             .mouseDownX = mouseDownX,
             .pressedEdgeBeats = model_.section.startBeatsOf(isStartEdge ? edge.index : edge.index + 1),
             .dragged = isStartEdge ? std::vector{edge.index} : draggedSlotsFor(edge.index)};
    beginDragAutoRepeat(Metrics::kAutoScrollMilliseconds);
}

void ChordRow::pressEmptyArea(const juce::MouseEvent& event)
{
    drag_ = {.kind = DragKind::Rectangle, .rectangleDrag = startRectangleDrag(event, selection_)};
    if (!drag_.rectangleDrag->addsToSelection)
    {
        clearSelection();
    }
    beginDragAutoRepeat(Metrics::kAutoScrollMilliseconds);
}

void ChordRow::resizeRectangle(const juce::MouseEvent& event)
{
    setHover({});
    drag_.rectangleDrag->resizeWithAutoScroll(*this, event, scaledToFont(*this, kAutoScrollEdge));
    changeSelection([this](ChordSelection& selection)
                    { selection = drag_.rectangleDrag->selectionWithTouched(blockAreas()); });
    setStatusMessage(*this, rectangleDragHint(selection_.size()));
    callbacks_.onSelectionRectangleChange();
}

std::vector<juce::Rectangle<std::int32_t>> ChordRow::blockAreas() const
{
    std::vector<juce::Rectangle<std::int32_t>> areas;
    for (std::size_t slot = 0; slot < layout_.blocks.size(); ++slot)
    {
        areas.push_back(blockBounds(slot).toNearestInt());
    }
    return areas;
}

void ChordRow::cancelRectangleDrag()
{
    const auto selectionBefore = drag_.rectangleDrag->selectionBefore;
    cancelDrag();
    changeSelection([&](ChordSelection& selection) { selection = selectionBefore; });
}

void ChordRow::cancelResize()
{
    const bool resizeStarted = drag_.snappedStep.has_value();
    cancelDrag();
    if (resizeStarted)
    {
        callbacks_.onResizeCancel();
    }
}

void ChordRow::finishRectangleDrag(const RectangleDrag& finished)
{
    if (finished.rectangle)
    {
        return;
    }
    const auto [kind, index] = hoverAt(finished.start.toFloat()).hit;
    if (kind == RowHitKind::AddBlockButton)
    {
        addAndSelectRest(insertAt(index));
    }
}

std::optional<juce::Rectangle<std::int32_t>> ChordRow::selectionRectangle() const
{
    return drag_.rectangleDrag ? drag_.rectangleDrag->rectangle : std::nullopt;
}

void ChordRow::mouseDrag(const juce::MouseEvent& event)
{
    if (!event.source.hasMovedSignificantlySincePressed())
    {
        return;
    }
    switch (drag_.kind)
    {
    case DragKind::ResizeStartEdge:
    case DragKind::ResizeEndEdge:
        dragResize(event.position.x);
        autoScrollAt(event.position);
        return;
    case DragKind::Pressed:
        startMove(event);
        return;
    case DragKind::Move:
        dragMove(event);
        return;
    case DragKind::SignPressed:
        startSignDrag(event);
        return;
    case DragKind::SignDragged:
        dragSign(event);
        return;
    case DragKind::Rectangle:
        resizeRectangle(event);
        return;
    case DragKind::None:
        return;
    }
}

void ChordRow::dragResize(const float x)
{
    const double beats = drag_.pressedEdgeBeats + (x - drag_.mouseDownX) / layout_.beatWidth;
    const auto step = static_cast<std::int64_t>(theory::roundSteps(beats, gridStepBeats()));
    if (step == drag_.snappedStep || drag_.pressedSlot >= model_.section.slots.size())
    {
        return;
    }
    if (!drag_.snappedStep)
    {
        callbacks_.onResizeStart(drag_.dragged.size());
    }
    drag_.snappedStep = step;
    if (drag_.kind == DragKind::ResizeStartEdge)
    {
        callbacks_.onResize(progression::MoveSlotStart{
            .index = drag_.pressedSlot, .startBeats = beats, .gridStepBeats = gridStepBeats()});
    }
    else
    {
        callbacks_.onResize(progression::ResizeSlots{.indices = drag_.dragged,
                                                     .draggedIndex = drag_.pressedSlot,
                                                     .endBeats = beats,
                                                     .gridStepBeats = gridStepBeats()});
    }
}

void ChordRow::startMove(const juce::MouseEvent& event)
{
    drag_.kind = DragKind::Move;
    setHover({});
    showHint();
    dragMove(event);
}

void ChordRow::dragMove(const juce::MouseEvent& event)
{
    const auto position = event.position;
    drag_.dragOffsetX = position.x - drag_.mouseDownX;
    updateDrop(position.x, event.mods.isAltDown());
    autoScrollAt(position);
    repaint();
}

void ChordRow::modifierKeysChanged(const juce::ModifierKeys& modifiers)
{
    if (drag_.kind == DragKind::Move)
    {
        updateDrop(getMouseXYRelative().toFloat().x, modifiers.isAltDown());
        repaint();
    }
}

std::optional<RowDrop> ChordRow::dropAt(const float x, const bool copying) const
{
    if (drag_.isMultiple())
    {
        return copying ? insertDropAt(layout_, x) : movedSlotsDropAt(layout_, model_.section, drag_.dragged, x);
    }
    return draggedSlotDropAt(layout_, model_.section, drag_.pressedSlot, x, copying);
}

void ChordRow::updateDrop(const float x, const bool copying)
{
    const auto drop = dropAt(x, copying);
    if (drop != drag_.drop || copying != drag_.copying)
    {
        drag_.drop = drop;
        drag_.copying = copying;
        updatePreview();
        layOutRepeatCount();
        updateCursor();
        showHint();
    }
}

void ChordRow::autoScrollAt(const juce::Point<float> position) const
{
    autoScrollParentViewport(*this, position, scaledToFont(*this, kAutoScrollEdge));
}

ChordRow::Drag ChordRow::resetDrag()
{
    auto ended = std::exchange(drag_, {});
    if (ended.rectangleDrag)
    {
        clearStatusMessage(*this);
        callbacks_.onSelectionRectangleChange();
    }
    return ended;
}

void ChordRow::cancelDrag()
{
    resetDrag();
    layOutRepeatCount();
    showHint();
    updateCursor();
    repaint();
}

void ChordRow::updatePreview()
{
    drag_.rejected = false;
    drag_.preview.reset();
    if (const auto* signDrag = currentSignDrag())
    {
        auto result = progression::applyEdit(model_.section, signMoveEdit(signDrag->target), model_.songMeter);
        auto layout = layoutSignMove(model_.section, result.section, model_.songMeter, gridStepBeats(), rowWidths(),
                                     static_cast<float>(visibleWidth_), signDrag->target);
        drag_.preview =
            DropPreview{.editedSection = std::move(result.section), .layout = std::move(layout), .changes = {}};
        return;
    }
    if (drag_.kind == DragKind::Move && drag_.drop && !replacedSlot())
    {
        auto result = progression::applyEdit(model_.section, slotDropEdit(drag_.dragged, *drag_.drop, drag_.copying),
                                             model_.songMeter);
        drag_.rejected = result.outcome == progression::EditOutcome::Rejected;
        drag_.preview = previewOf(std::move(result));
    }
}

std::optional<ChordRow::DropPreview> ChordRow::previewOf(progression::EditResult result) const
{
    if (result.changes.insertedSlots.count == 0)
    {
        return std::nullopt;
    }
    auto layout = layoutOf(result.section);
    return DropPreview{
        .editedSection = std::move(result.section), .layout = std::move(layout), .changes = std::move(result.changes)};
}

const ChordRow::DropPreview* ChordRow::dropPreview() const
{
    if (drag_.preview)
    {
        return &*drag_.preview;
    }
    return incoming_.preview ? &*incoming_.preview : nullptr;
}

const ChordRowLayout& ChordRow::drawnLayout() const
{
    const auto* preview = dropPreview();
    return preview != nullptr ? preview->layout : layout_;
}

void ChordRow::mouseUp(const juce::MouseEvent&)
{
    finishDrag(resetDrag());
    refreshHover();
    layOutRepeatCount();
    showHint();
    updateCursor();
    repaint();
}

void ChordRow::finishDrag(const Drag& finished)
{
    switch (finished.kind)
    {
    case DragKind::ResizeStartEdge:
    case DragKind::ResizeEndEdge:
        if (finished.snappedStep)
        {
            callbacks_.onResizeEnd();
            relayout();
        }
        return;
    case DragKind::Pressed:
        if (finished.isMultiple())
        {
            selectAndAudition(finished.pressedSlot);
        }
        return;
    case DragKind::Move:
        finishMove(finished);
        return;
    case DragKind::SignPressed:
        if (finished.sign->from.kind == SignKind::RepeatEnd)
        {
            openRepeatCount();
        }
        return;
    case DragKind::SignDragged:
        finishSignDrag(*finished.sign);
        return;
    case DragKind::Rectangle:
        finishRectangleDrag(*finished.rectangleDrag);
        return;
    case DragKind::None:
        return;
    }
}

void ChordRow::finishMove(const Drag& finished)
{
    if (finished.drop)
    {
        const auto& moveOrCopy = finished.copying ? callbacks_.onCopy : callbacks_.onMove;
        moveOrCopy(finished.dragged, *finished.drop);
    }
}

void ChordRow::clampSelectionToSlots()
{
    changeSelection([count = model_.section.slots.size()](ChordSelection& selection) { selection.clampTo(count); });
}

bool ChordRow::canType(const std::size_t index) const
{
    const auto count = model_.section.slots.size();
    return index < count || (index == count && progression::canInsertBar(model_.section, count, model_.songMeter));
}

juce::Rectangle<float> ChordRow::typedBlockBounds(const std::size_t index) const
{
    return index < layout_.blocks.size() ? blockBounds(index) : addBlockButtonBounds(layout_);
}

juce::Rectangle<float> ChordRow::typingBounds(const std::size_t index) const
{
    const auto area = typedBlockBounds(index);
    const auto width = std::max(area.getWidth(), scaledLength(*this, Metrics::kMinTypingWidth));
    const auto left = std::min(area.getX(), static_cast<float>(getWidth()) - width);
    return area.withX(std::max(0.0f, left)).withWidth(width);
}

ChordField::Geometry ChordRow::fieldGeometry(const std::size_t index) const
{
    const auto field = typingBounds(index);
    const auto block = typedBlockBounds(index);
    // The field's lit edge goes in the gap under the block, so its sunken area covers the block.
    const auto bounds = field.withHeight(field.getHeight() + Metrics::kOutlineWidth);
    const auto nameArea = blockNameArea(block, blockSizes(block).sidePadding).translated(-field.getX(), -field.getY());
    return {.bounds = bounds.toNearestInt(), .nameArea = nameArea};
}

void ChordRow::openField(const std::size_t index)
{
    if (!canType(index))
    {
        field_.close();
        return;
    }
    select(index < model_.section.slots.size() ? std::optional(index) : std::nullopt);
    scrollIntoView(typingBounds(index));
    field_.open(index, hasChordAt(index) ? model_.slotTexts[index].label : std::string{}, fieldGeometry(index));
}

bool ChordRow::hasChordAt(const std::size_t index) const
{
    const auto& slots = model_.section.slots;
    return index < slots.size() && slots[index].chord;
}

void ChordRow::typeNext(const std::size_t index)
{
    if (canType(index + 1))
    {
        openField(index + 1);
        return;
    }
    field_.close();
    grabKeyboardFocus();
}

bool ChordRow::keyPressed(const juce::KeyPress& key)
{
    if (isResizing())
    {
        if (key == juce::KeyPress::escapeKey)
        {
            cancelResize();
        }
        return true;
    }
    if (key == juce::KeyPress::escapeKey)
    {
        if (drag_.rectangleDrag)
        {
            cancelRectangleDrag();
        }
        else if (drag_.kind == DragKind::Move || drag_.sign)
        {
            cancelDrag();
        }
        else
        {
            select(std::nullopt);
        }
        return true;
    }
    if (isSelectionStepKey(key))
    {
        return stepSelection(key.getKeyCode() == juce::KeyPress::rightKey, key.getModifiers().isShiftDown());
    }
    return runCommandKey(key);
}

bool ChordRow::stepSelection(const bool towardsEnd, const bool extending)
{
    if (editingChord_)
    {
        stepSelectionToNextChord(towardsEnd);
        return true;
    }
    const auto count = model_.section.slots.size();
    if (count == 0)
    {
        return false;
    }
    const auto slot = steppedSlot(selection_.focus(), towardsEnd, count);
    select(slot, extending ? SelectMode::Extend : SelectMode::Only);
    scrollBlockIntoView(slot);
    return true;
}

void ChordRow::stepSelectionToNextChord(const bool towardsEnd)
{
    const auto focus = selection_.focus();
    if (!focus)
    {
        return;
    }
    if (const auto slot = nearestSlotWithChord(model_.section.slots, *focus, towardsEnd))
    {
        selectAndScrollTo({.first = *slot, .count = 1});
    }
}

void ChordRow::setPlayhead(const std::optional<double> writtenBeats)
{
    if (writtenBeats == playheadBeats_)
    {
        return;
    }
    repaintPlayhead();
    playheadBeats_ = writtenBeats;
    repaintPlayhead();
    followPlayhead();
}

void ChordRow::setPlaying(const bool playing)
{
    playing_ = playing;
    if (playing)
    {
        if (drag_.sign)
        {
            cancelDrag();
        }
        repeatCount_.closePopup();
    }
    showHint();
    repaint();
}

std::optional<ChordRow::Playhead> ChordRow::playhead() const
{
    if (!playheadBeats_)
    {
        return std::nullopt;
    }
    const float x = xAt(drawnLayout(), *playheadBeats_);
    const float top = rulerArea().getY();
    return Playhead{.line = {leftInside(*this, x, kPlayheadWidth), top, kPlayheadWidth, laneArea().getBottom() - top},
                    .head = {leftInside(*this, x, kPlayheadHeadWidth), top, kPlayheadHeadWidth, kPlayheadHeadHeight}};
}

void ChordRow::repaintPlayhead()
{
    if (const auto areas = playhead())
    {
        repaint(areas->line.getUnion(areas->head).expanded(1.0f, 0.0f).getSmallestIntegerContainer());
    }
}

juce::Rectangle<float> ChordRow::blockNameArea(const juce::Rectangle<float> block, const float sidePadding) const
{
    return block.reduced(sidePadding, 0.0f)
        .withTrimmedTop(scaledLength(*this, Metrics::kChordBlockPadding))
        .withHeight(scaledLength(*this, Metrics::kChordBlockNameHeight));
}

} // namespace guitarcomposer::plugin
