// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/ChordRow.h"

#include "engine/progression/Slots.h"
#include "engine/theory/time/Beats.h"
#include "plugin/ScrollRange.h"
#include "plugin/chords/ChordPlacement.h"
#include "plugin/chords/RepeatHint.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/chords/ChordRowHint.h"
#include "plugin/ui/chords/ChordRowStyle.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kRowHint =
    "Click a chord to hear it. Ctrl+click or Shift+click to select more. Press Enter or "
    "right-click to type a new one. Drag to move it. Alt-drag to copy it or replace another chord.";
constexpr auto kMultipleSelectedHint = "Ctrl+click a chord to add it or take it out. "
                                       "Shift+click selects the chords up to it. "
                                       "Right-click for what you can do with them.";
constexpr auto kMultipleDraggedHint = "Drop them to move them here. Hold Alt to copy them.";
constexpr auto kSelectedLabelSeparator = ", ";
constexpr auto kAddHint = "Click to add a bar of rest. Press Enter to type a chord into it.";
constexpr auto kEndEdgeHint = "Drag to change how long the chord lasts.";
constexpr auto kStartEdgeHint = "Drag to change where the chord starts. The chord before it gets longer or shorter.";
constexpr auto kTypingHint =
    "Type a chord, like Am7 or D/F♯. Press Enter or click anywhere to keep it, or Tab to go on to the next one.";

constexpr float kPlayheadHeadWidth = 10.0f;
constexpr float kPlayheadHeadHeight = 7.0f;
constexpr float kInsertButtonMinScale = 1.1f;
constexpr std::int32_t kAutoScrollEdge = 30;
constexpr std::int32_t kAutoScrollSpeed = 12;

float leftInside(const juce::Component& component, const float centreX, const float width)
{
    return leftInsideRow(centreX - width / 2, width, static_cast<float>(component.getWidth()));
}

RowDrop insertAt(const std::size_t index)
{
    return {.kind = DropKind::Insert, .index = index};
}

Hint multipleHint(const std::size_t count, const char* text)
{
    return {.label = chordsLabel(count), .text = text};
}

Hint hoverHint(const RowHit& hit, const std::vector<SlotText>& slotTexts, const ChordSelection& selection)
{
    switch (hit.kind)
    {
    case RowHitKind::Gap:
    case RowHitKind::AddBlockButton:
        return {.label = kHintLabel, .text = kAddHint};
    case RowHitKind::StartEdge:
        return {.label = kHintLabel, .text = kStartEdgeHint};
    case RowHitKind::EndEdge:
        return {.label = kHintLabel, .text = kEndEdgeHint};
    case RowHitKind::Block:
        if (selection.isInMultiSelection(hit.index))
        {
            return multipleHint(selection.size(), kMultipleSelectedHint);
        }
        if (hit.index < slotTexts.size())
        {
            return {.label = textOf(slotTexts[hit.index].label), .text = kRowHint};
        }
        break;
    case RowHitKind::Sign:
    case RowHitKind::None:
        break;
    }
    return {.label = kHintLabel, .text = kRowHint};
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
    : callbacks_(std::move(callbacks)), field_({.typed = callbacks_.typed,
                                                .checked = callbacks_.checked,
                                                .tabbed = [this](const std::size_t index) { typeNext(index); },
                                                .finished = [this] { grabKeyboardFocus(); }}),
      repeatCount_({.opened = callbacks_.repeatCount.opened,
                    .passCountChosen = callbacks_.repeatCount.passCountChosen,
                    .closed = [this]
                    {
                        layOutRepeatCount();
                        if (callbacks_.repeatCount.closed)
                        {
                            callbacks_.repeatCount.closed();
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

void ChordRow::setModel(ChordRowModel model)
{
    const bool labelsChanged =
        !std::ranges::equal(model.slotTexts, model_.slotTexts, {}, &SlotText::label, &SlotText::label);
    const bool sectionChanged = model.section != model_.section;
    const bool otherSection = model.section.id != model_.section.id;
    const bool textsChanged = model.slotTexts != model_.slotTexts;
    if ((sectionChanged || otherSection) && (drag_.kind == DragKind::Move || drag_.kind == DragKind::Pressed))
    {
        cancelMove();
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

void ChordRow::shapeBlockTexts()
{
    blockTexts_.clear();
    for (std::size_t slot = 0; slot < model_.slotTexts.size(); ++slot)
    {
        blockTexts_.push_back(shapedText(model_.slotTexts[slot], !model_.section.slots[slot].chord));
    }
    restText_ = shapedText({.label = std::string(kRestLabel), .numeral = {}}, true);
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
    layout_ = layoutChordRow(model_.section, model_.songMeter, gridStepBeats(), rowWidths(),
                             static_cast<float>(visibleWidth_));
    updatePreview();
    setSize(static_cast<std::int32_t>(std::ceil(layout_.width)), preferredHeight());
    if (const auto index = field_.index())
    {
        field_.place(fieldPlacement(*index));
    }
    layOutRepeatCount();
    repaint();
}

RowWidths ChordRow::rowWidths() const
{
    return {.beatWidth = scaledLength(*this, Metrics::kChordRowBeatWidth),
            .signWidth = scaledLength(*this, Metrics::kRepeatSignWidth)};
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

juce::Rectangle<float> ChordRow::blockBounds(const std::size_t slot) const
{
    return openedForInsert(spanBounds(layout_.blocks[slot]), slot);
}

juce::Rectangle<float> ChordRow::openedForInsert(juce::Rectangle<float> area, const std::size_t index) const
{
    const auto drop = hoveredGapDrop();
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
    const auto hit = hitAt(layout_, position.x, areaAt(position.y), selection_.single(), hitDistances);
    if (hit.kind == RowHitKind::Sign)
    {
        return {.hit = hit, .insertDrop = std::nullopt};
    }
    const auto gapDistance = hit.kind == RowHitKind::Gap ? hitDistances.insertButton
                                                         : scaledLength(*this, Metrics::kInsertButtonShowDistance);
    return {.hit = hit, .insertDrop = gapAt(layout_, position.x, gapDistance)};
}

void ChordRow::refreshHover()
{
    if (hover_.incomingDrag != IncomingDrag::None)
    {
        setHover(isDragAndDropActiveIn(*this)
                     ? dropHoverAt(static_cast<float>(getMouseXYRelative().x), hover_.incomingDrag)
                     : Hover{});
    }
    else if (drag_.kind == DragKind::None && isMouseOver())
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
    hover_ = hover;
    showHint();
    updateCursor();
    layOutRepeatCount();
    repaint();
}

bool ChordRow::isResizing() const
{
    return drag_.kind == DragKind::ResizeStart || drag_.kind == DragKind::ResizeEnd;
}

void ChordRow::updateCursor()
{
    if (drag_.copying)
    {
        setMouseCursor(juce::MouseCursor::CopyingCursor);
        return;
    }
    const bool resize = isResizing() || isEdge(hover_.hit.kind);
    setMouseCursor(resize ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
}

void ChordRow::showHint()
{
    if (const auto& repeat = model_.section.repeat;
        repeat && hover_.hit.kind == RowHitKind::Sign && isEndSign(hover_.hit.index))
    {
        setHint(*this, {.label = kRepeatLabel, .text = textOf(repeatCountHint(repeat->passCount, playing_))});
        return;
    }
    if (const auto hint = signDropHint())
    {
        setHint(*this, *hint);
        return;
    }
    if (drag_.kind == DragKind::Move && drag_.isMultiple())
    {
        setHint(*this, multipleHint(drag_.dragged.size(), kMultipleDraggedHint));
        return;
    }
    const bool hasIncomingDrag = hover_.incomingDrag != IncomingDrag::None;
    setHint(*this, hoverHint(hasIncomingDrag ? RowHit{} : hover_.hit, model_.slotTexts, selection_));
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
        if (callbacks_.selectionChanged)
        {
            callbacks_.selectionChanged();
        }
    }
    if (selection_.single() != before.single() && callbacks_.selected)
    {
        callbacks_.selected(selection_.single());
    }
}

void ChordRow::selectAndAudition(const std::size_t slot)
{
    select(slot);
    if (hasChordAt(slot))
    {
        callbacks_.auditioned(slot);
    }
}

void ChordRow::selectAddedRest(const RowDrop drop)
{
    if (callbacks_.restAdded(drop))
    {
        select(drop.index);
    }
}

void ChordRow::selectAndShow(const std::size_t slot)
{
    select(slot);
    scrollToShowBlock(slot);
}

void ChordRow::scrollToShowBlock(const std::size_t slot) const
{
    scrollToShow(blockBounds(slot));
}

void ChordRow::scrollToShow(const juce::Rectangle<float> area) const
{
    auto* viewport = findParentComponentOfClass<juce::Viewport>();
    if (viewport == nullptr)
    {
        return;
    }
    const auto roundedArea = area.getSmallestIntegerContainer().toFloat();
    const auto view = viewport->getViewArea();
    const auto left = scrolledToShow(static_cast<float>(view.getX()), static_cast<float>(view.getWidth()),
                                     {.left = roundedArea.getX(), .right = roundedArea.getRight()});
    viewport->setViewPosition(juce::roundToInt(left), view.getY());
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
    field_.commitQuietly();
    grabKeyboardFocus();
    const auto hover = hoverAt(event.position);
    const auto [kind, index] = hover.hit;
    if (event.mods.isPopupMenu())
    {
        if (kind == RowHitKind::Block || isEdge(kind))
        {
            if (!selection_.contains(index))
            {
                select(index);
            }
            showBlockMenu();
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
            selectAddedRest(*drop);
        }
        return;
    case RowHitKind::AddBlockButton:
        selectAddedRest(insertAt(index));
        return;
    case RowHitKind::StartEdge:
    case RowHitKind::EndEdge:
        drag_ = {.kind = kind == RowHitKind::StartEdge ? DragKind::ResizeStart : DragKind::ResizeEnd, .slot = index};
        beginDragAutoRepeat(Metrics::kAutoScrollMilliseconds);
        callbacks_.resizeStarted();
        return;
    case RowHitKind::Block:
        pressBlock(index);
        return;
    case RowHitKind::Sign:
        if (isEndSign(index))
        {
            openRepeatCount();
        }
        return;
    case RowHitKind::None:
        select(std::nullopt);
        return;
    }
}

bool ChordRow::selectWithModifiers(const juce::MouseEvent& event)
{
    const bool toggling = event.mods.isCommandDown();
    if (!toggling && !event.mods.isShiftDown())
    {
        return false;
    }
    const auto block = areaAt(event.position.y) == RowArea::Lane ? blockAt(layout_, event.position.x) : std::nullopt;
    if (!block)
    {
        return false;
    }
    select(*block, toggling ? SelectMode::Toggle : SelectMode::Extend);
    return true;
}

void ChordRow::pressBlock(const std::size_t slot)
{
    const bool dragsSelection = selection_.isInMultiSelection(slot);
    drag_ = {
        .kind = DragKind::Pressed, .slot = slot, .dragged = dragsSelection ? selection_.indices() : std::vector{slot}};
    beginDragAutoRepeat(Metrics::kAutoScrollMilliseconds);
    if (!dragsSelection)
    {
        selectAndAudition(slot);
    }
}

void ChordRow::mouseDrag(const juce::MouseEvent& event)
{
    switch (drag_.kind)
    {
    case DragKind::ResizeStart:
    case DragKind::ResizeEnd:
        dragResize(event.position.x);
        autoScrollAt(event.position);
        return;
    case DragKind::Pressed:
        if (event.mouseWasDraggedSinceMouseDown())
        {
            startMove(event);
        }
        return;
    case DragKind::Move:
        dragMove(event);
        return;
    case DragKind::None:
        return;
    }
}

void ChordRow::dragResize(const float x)
{
    const double beats = beatsAt(layout_, x);
    const auto step = static_cast<std::int64_t>(theory::roundSteps(beats, gridStepBeats()));
    if (step == drag_.snappedStep || drag_.slot >= model_.section.slots.size())
    {
        return;
    }
    drag_.snappedStep = step;
    if (drag_.kind == DragKind::ResizeStart)
    {
        callbacks_.startMovedTo(drag_.slot, beats, gridStepBeats());
    }
    else
    {
        callbacks_.resizedTo(drag_.slot, beats - model_.section.startBeatsOf(drag_.slot), gridStepBeats());
    }
}

void ChordRow::startMove(const juce::MouseEvent& event)
{
    drag_.kind = DragKind::Move;
    drag_.erasedIfMoved = progression::slotsErasedByMove(model_.section, drag_.dragged);
    setHover({});
    showHint();
    dragMove(event);
}

std::span<const std::size_t> ChordRow::erasedByDrop() const
{
    if (drag_.copying)
    {
        return {};
    }
    return drag_.erasedIfMoved;
}

void ChordRow::dragMove(const juce::MouseEvent& event)
{
    const auto position = event.position;
    drag_.dragOffsetX = position.x - event.mouseDownPosition.x;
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
        return insertDropAt(layout_, x);
    }
    return draggedSlotDropAt(layout_, model_.section, drag_.slot, x, copying);
}

void ChordRow::updateDrop(const float x, const bool copying)
{
    const auto drop = dropAt(x, copying);
    const auto insertUnderPointer =
        drop && drop->kind == DropKind::Insert ? std::optional(insertDropAt(layout_, x)) : std::nullopt;
    if (drop != drag_.drop || insertUnderPointer != drag_.insertUnderPointer || copying != drag_.copying)
    {
        drag_.drop = drop;
        drag_.insertUnderPointer = insertUnderPointer;
        drag_.copying = copying;
        updatePreview();
        layOutRepeatCount();
        updateCursor();
        showHint();
    }
}

void ChordRow::autoScrollAt(const juce::Point<float> position) const
{
    if (auto* viewport = findParentComponentOfClass<juce::Viewport>())
    {
        const auto inViewport = viewport->getLocalPoint(this, position).toInt();
        viewport->autoScroll(inViewport.x, inViewport.y, scaledToFont(*this, kAutoScrollEdge),
                             scaledToFont(*this, kAutoScrollSpeed));
    }
}

void ChordRow::cancelMove()
{
    drag_ = {};
    layOutRepeatCount();
    showHint();
    repaint();
}

void ChordRow::updatePreview()
{
    drag_.preview.reset();
    if (drag_.kind != DragKind::Move || !drag_.drop || replacedSlot())
    {
        return;
    }
    auto previewSection = model_.section;
    auto result = placeDragged(previewSection, drag_.dragged, *drag_.drop, drag_.copying, model_.songMeter);
    if (!result)
    {
        return;
    }
    drag_.preview = DropPreview{.layout = layoutChordRow(previewSection, model_.songMeter, gridStepBeats(), rowWidths(),
                                                         static_cast<float>(visibleWidth_)),
                                .result = std::move(*result)};
}

const ChordRowLayout& ChordRow::paintedLayout() const
{
    return drag_.preview ? drag_.preview->layout : layout_;
}

void ChordRow::mouseUp(const juce::MouseEvent&)
{
    const bool wasResizing = isResizing();
    const auto finished = std::exchange(drag_, {});
    if (wasResizing)
    {
        callbacks_.resizeEnded();
    }
    else if (finished.kind == DragKind::Move)
    {
        finishMove(finished);
    }
    else if (finished.isMultiple())
    {
        selectAndAudition(finished.slot);
    }
    refreshHover();
    layOutRepeatCount();
    showHint();
    updateCursor();
    repaint();
}

void ChordRow::finishMove(const Drag& finished)
{
    if (!finished.drop)
    {
        return;
    }
    if (finished.isMultiple())
    {
        finishMultipleMove(finished);
        return;
    }
    const auto& place = finished.copying ? callbacks_.copied : callbacks_.moved;
    if (const auto dropped = place(finished.slot, *finished.drop))
    {
        select(*dropped);
    }
}

void ChordRow::finishMultipleMove(const Drag& finished)
{
    const auto& place = finished.copying ? callbacks_.copiedMultiple : callbacks_.movedMultiple;
    if (const auto first = place(finished.dragged, *finished.drop))
    {
        selectRange(*first, finished.dragged.size());
    }
}

void ChordRow::clampSelectionToSlots()
{
    changeSelection([count = model_.section.slots.size()](ChordSelection& selection) { selection.clampTo(count); });
}

bool ChordRow::canType(const std::size_t index) const
{
    const auto count = model_.section.slots.size();
    return index < count || (index == count && !progression::isFull(model_.section));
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

ChordField::Placement ChordRow::fieldPlacement(const std::size_t index) const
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
    scrollToShow(typingBounds(index));
    field_.open(index, hasChordAt(index) ? model_.slotTexts[index].label : std::string{}, fieldPlacement(index));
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
    if (key == juce::KeyPress::escapeKey)
    {
        if (drag_.kind == DragKind::Move)
        {
            cancelMove();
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
    const auto count = model_.section.slots.size();
    if (count == 0)
    {
        return false;
    }
    const auto slot = steppedSlot(selection_.focus(), towardsEnd, count);
    select(slot, extending ? SelectMode::Extend : SelectMode::Only);
    scrollToShowBlock(slot);
    return true;
}

void ChordRow::showPlayhead(const std::optional<double> writtenBeats)
{
    if (writtenBeats == playheadBeats_)
    {
        return;
    }
    repaintPlayhead();
    playheadBeats_ = writtenBeats;
    repaintPlayhead();
}

void ChordRow::showPlaying(const bool playing)
{
    playing_ = playing;
    if (playing)
    {
        repeatCount_.closePopup();
    }
}

std::optional<juce::Rectangle<std::int32_t>> ChordRow::repeatCountBounds() const
{
    if (!model_.section.repeat)
    {
        return std::nullopt;
    }
    auto span = repeatCountSpanIn(paintedLayout());
    if (!span)
    {
        return std::nullopt;
    }
    const auto height = scaledLength(*this, Metrics::kRepeatCountHeight);
    return juce::Rectangle(span->left, (rulerHeight() - height) / 2, span->width, height).toNearestInt();
}

std::optional<RowSpan> ChordRow::repeatCountSpanIn(const ChordRowLayout& layout) const
{
    return repeatCountSpan(layout, static_cast<float>(repeatCount_.preferredWidth()),
                           kRulerTextInset - kRepeatCountBarNumberGap);
}

bool ChordRow::isEndSign(const std::size_t signPosition) const
{
    return endSignPosition(layout_) == signPosition;
}

bool ChordRow::openRepeatCount()
{
    const auto end = endSignPosition(layout_);
    if (playing_ || !end)
    {
        return false;
    }
    const auto endSign = laneArea().withX(layout_.signs[*end].left).withWidth(layout_.signWidth);
    scrollToShow(endSign);
    repeatCount_.openPopup(*this, endSign.toNearestInt());
    layOutRepeatCount();
    return true;
}

void ChordRow::layOutRepeatCount()
{
    const auto bounds = repeatCountBounds();
    if (!bounds)
    {
        repeatCount_.closePopup();
        repeatCount_.setVisible(false);
        return;
    }
    repeatCount_.setBounds(*bounds);
    const auto insertButton = insertButtonBounds();
    const bool underInsertButton = insertButton && insertButton->intersects(bounds->toFloat());
    repeatCount_.setVisible(repeatCount_.isDisplayed() && !underInsertButton);
}

std::optional<ChordRow::Playhead> ChordRow::playhead() const
{
    if (!playheadBeats_)
    {
        return std::nullopt;
    }
    const float x = xAt(layout_, *playheadBeats_);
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
