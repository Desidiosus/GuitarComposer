// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/ChordRow.h"

#include "engine/analysis/Beats.h"
#include "plugin/ScrollRange.h"
#include "plugin/sketch/ChordPlacement.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/sketch/ChordRowHint.h"
#include "plugin/ui/sketch/ChordRowStyle.h"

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
constexpr auto kSeveralSelectedHint = "Ctrl+click a chord to add it or take it out. "
                                      "Shift+click selects the chords up to it. "
                                      "Right-click for what you can do with them.";
constexpr auto kSeveralDraggedHint = "Drop them to move them here. Hold Alt to copy them.";
constexpr auto kSelectedLabelSeparator = ", ";
constexpr auto kAddHint = "Click to add a bar of rest. Press Enter to type a chord into it.";
constexpr auto kEndEdgeHint = "Drag to change how long the chord lasts.";
constexpr auto kStartEdgeHint = "Drag to change where the chord starts. The chord before it gets longer or shorter.";
constexpr auto kTypingHint =
    "Type a chord, like Am7 or D/F♯. Press Enter or click anywhere to keep it, or Tab to go on to the next one.";

constexpr float kPlayheadHeadWidth = 10.0f;
constexpr float kPlayheadHeadHeight = 7.0f;
constexpr float kAddButtonMinScale = 1.1f;
constexpr std::int32_t kAutoScrollEdge = 30;
constexpr std::int32_t kAutoScrollSpeed = 12;

float leftInside(const juce::Component& component, const float centreX, const float width)
{
    return leftInsideRow(centreX - width / 2, width, static_cast<float>(component.getWidth()));
}

RowDrop insertAt(const std::size_t boundary)
{
    return {.kind = DropKind::Insert, .index = boundary};
}

Hint severalHint(const std::size_t count, const char* text)
{
    return {.label = chordsLabel(count), .text = text};
}

Hint hoverHint(const RowTarget& target, const std::vector<SlotText>& slotTexts, const ChordSelection& selection)
{
    switch (target.hit)
    {
    case RowHit::Gap:
    case RowHit::Ghost:
        return {.label = kHintLabel, .text = kAddHint};
    case RowHit::StartEdge:
        return {.label = kHintLabel, .text = kStartEdgeHint};
    case RowHit::EndEdge:
        return {.label = kHintLabel, .text = kEndEdgeHint};
    case RowHit::Block:
        if (selection.isOneOfSeveral(target.index))
        {
            return severalHint(selection.size(), kSeveralSelectedHint);
        }
        if (target.index < slotTexts.size())
        {
            return {.label = textOf(slotTexts[target.index].label), .text = kRowHint};
        }
        break;
    case RowHit::None:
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
                                                .finished = [this] { grabKeyboardFocus(); }})
{
    setWantsKeyboardFocus(true);
    setHint(*this, {.label = kHintLabel, .text = kRowHint});
    setHint(field_, {.label = kHintLabel, .text = textOf(kTypingHint)});
    addChildComponent(field_);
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
    if (textsChanged)
    {
        shapeBlockTexts();
    }
    if (otherSection)
    {
        field_.close();
        select(std::nullopt);
    }
    keepSelectionWithinSlots();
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

NameRoom ChordRow::nameRoom(const juce::Rectangle<float> block) const
{
    const BlockPaddings paddings{.bar = scaledLength(*this, Metrics::kChordBlockPadding),
                                 .halfBar = scaledLength(*this, Metrics::kChordBlockHalfBarPadding),
                                 .beat = scaledLength(*this, Metrics::kChordBlockBeatPadding)};
    return {.blockWidth = block.getWidth(),
            .sidePadding = blockSidePadding(block.getWidth(), layout_.beatWidth, paddings),
            .turnedLength = block.getHeight() - 2 * scaledLength(*this, Metrics::kChordBlockTurnedPadding),
            .narrowWidth = scaledLength(*this, Metrics::kChordBlockNarrowWidth),
            .nameMinWidth = scaledLength(*this, Metrics::kChordBlockNameMinWidth)};
}

void ChordRow::relayout()
{
    layout_ = layoutChordRow(model_.section, model_.songMeter, gridStepBeats(), rowScale(),
                             static_cast<float>(visibleWidth_));
    updateLanding();
    setSize(static_cast<std::int32_t>(std::ceil(layout_.width)), preferredHeight());
    if (const auto index = field_.index())
    {
        field_.place(fieldPlacement(*index));
    }
    repaint();
}

RowScale ChordRow::rowScale() const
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
    return widthForFont(*this, Metrics::kChordRowRulerHeight) + widthForFont(*this, Metrics::kChordBlockHeight);
}

float ChordRow::rulerHeight() const
{
    return scaledLength(*this, Metrics::kChordRowRulerHeight);
}

RowBand ChordRow::bandAt(const float y) const
{
    return y < rulerHeight() ? RowBand::Ruler : RowBand::Chords;
}

juce::Rectangle<float> ChordRow::rulerArea() const
{
    return getLocalBounds().toFloat().withHeight(rulerHeight());
}

juce::Rectangle<float> ChordRow::gridArea() const
{
    return getLocalBounds().toFloat().withTrimmedTop(rulerHeight());
}

juce::Rectangle<float> ChordRow::spanBounds(const RowSpan& span) const
{
    return gridArea().withX(span.left).withWidth(span.width).reduced(kBlockInset);
}

juce::Rectangle<float> ChordRow::blockBounds(const std::size_t slot) const
{
    auto area = spanBounds(layout_.blocks[slot]);
    const auto drop = hoveredGapDrop();
    if (!drop)
    {
        return area;
    }
    const auto gap = drop->index;
    const bool gapHasSign = signAt(layout_, gap).has_value();
    const bool shrinkBlockBefore = !gapHasSign || drop->segmentSource == sketch::SegmentSource::PreviousSlot;
    const bool shrinkBlockAfter = !gapHasSign || drop->segmentSource == sketch::SegmentSource::NextSlot;
    if (shrinkBlockBefore && slot + 1 == gap)
    {
        area.removeFromRight(kHoveredGapOffset);
    }
    else if (shrinkBlockAfter && slot == gap)
    {
        area.removeFromLeft(kHoveredGapOffset);
    }
    return area;
}

juce::Rectangle<float> ChordRow::ghostBounds() const
{
    return layout_.ghost ? spanBounds(*layout_.ghost) : juce::Rectangle<float>{};
}

float ChordRow::addButtonScale() const
{
    return std::max(fontScaleOf(*this), kAddButtonMinScale);
}

float ChordRow::addButtonSize() const
{
    return std::round(static_cast<float>(Metrics::kAddButtonSize) * addButtonScale());
}

juce::Rectangle<float> ChordRow::insertButtonBounds(const float x) const
{
    const auto size = addButtonSize();
    const auto barLineCentre = x + kBarLineWidth / 2;
    return juce::Rectangle(size, size)
        .withPosition(leftInside(*this, barLineCentre, size), rulerArea().getCentreY() - size / 2);
}

ChordRow::Hover ChordRow::hoverAt(const juce::Point<float> position) const
{
    if (!getLocalBounds().toFloat().contains(position))
    {
        return {};
    }
    const auto band = bandAt(position.y);
    const RowReach reach{.addButton = addButtonSize() / 2, .edge = scaledLength(*this, Metrics::kEdgeReach)};
    const auto target = hitAt(layout_, position.x, band, selection_.single(), reach);
    if (target.hit == RowHit::Gap)
    {
        return {.target = target, .offered = insertAt(target.index)};
    }
    const auto offerReach = scaledLength(*this, Metrics::kAddButtonOfferReach);
    const auto gap = gapAt(layout_, position.x, offerReach);
    return {.target = target, .offered = gap ? std::optional(insertAt(*gap)) : std::nullopt};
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
    const bool resize = isResizing() || isEdge(hover_.target.hit);
    setMouseCursor(resize ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
}

void ChordRow::showHint()
{
    if (const auto hint = signDropHint())
    {
        setHint(*this, *hint);
        return;
    }
    if (drag_.kind == DragKind::Move && drag_.isSeveral())
    {
        setHint(*this, severalHint(drag_.dragged.size(), kSeveralDraggedHint));
        return;
    }
    const bool hasIncomingDrag = hover_.incomingDrag != IncomingDrag::None;
    setHint(*this, hoverHint(hasIncomingDrag ? RowTarget{} : hover_.target, model_.slotTexts, selection_));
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

void ChordRow::selectAddedRest(const std::size_t boundary)
{
    if (callbacks_.restAdded(boundary))
    {
        select(boundary);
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
    const auto shown = area.getSmallestIntegerContainer().toFloat();
    const auto view = viewport->getViewArea();
    const auto left = scrolledToShow(static_cast<float>(view.getX()), static_cast<float>(view.getWidth()),
                                     {.left = shown.getX(), .right = shown.getRight()});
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
    const auto [hit, index] = hoverAt(event.position).target;
    if (event.mods.isPopupMenu())
    {
        if (hit == RowHit::Block || isEdge(hit))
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
    switch (hit)
    {
    case RowHit::Gap:
    case RowHit::Ghost:
        selectAddedRest(index);
        return;
    case RowHit::StartEdge:
    case RowHit::EndEdge:
        drag_ = {.kind = hit == RowHit::StartEdge ? DragKind::ResizeStart : DragKind::ResizeEnd, .slot = index};
        beginDragAutoRepeat(Metrics::kAutoScrollMilliseconds);
        callbacks_.resizeStarted();
        return;
    case RowHit::Block:
        pressBlock(index);
        return;
    case RowHit::None:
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
    const auto block = bandAt(event.position.y) == RowBand::Chords ? blockAt(layout_, event.position.x) : std::nullopt;
    if (!block)
    {
        return false;
    }
    select(*block, toggling ? SelectMode::Toggle : SelectMode::Extend);
    return true;
}

void ChordRow::pressBlock(const std::size_t slot)
{
    const bool keepsSeveral = selection_.isOneOfSeveral(slot);
    drag_ = {
        .kind = DragKind::Pressed, .slot = slot, .dragged = keepsSeveral ? selection_.indices() : std::vector{slot}};
    beginDragAutoRepeat(Metrics::kAutoScrollMilliseconds);
    if (!keepsSeveral)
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
    const auto step = static_cast<std::int64_t>(analysis::roundSteps(beats, gridStepBeats()));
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
    drag_.removedIfMoved = sketch::slotsRemovedByMove(model_.section, drag_.dragged);
    setHover({});
    showHint();
    dragMove(event);
}

std::span<const std::size_t> ChordRow::removedByDrop() const
{
    if (drag_.copying)
    {
        return {};
    }
    return drag_.removedIfMoved;
}

void ChordRow::dragMove(const juce::MouseEvent& event)
{
    const auto position = event.position;
    drag_.liftOffset = position.x - event.mouseDownPosition.x;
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
    if (drag_.isSeveral())
    {
        return insertDropAt(layout_, x);
    }
    return slotDropAt(layout_, model_.section, drag_.slot, x, copying);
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
        updateLanding();
        updateCursor();
        showHint();
    }
}

void ChordRow::autoScrollAt(const juce::Point<float> position) const
{
    if (auto* viewport = findParentComponentOfClass<juce::Viewport>())
    {
        const auto inViewport = viewport->getLocalPoint(this, position).toInt();
        viewport->autoScroll(inViewport.x, inViewport.y, widthForFont(*this, kAutoScrollEdge),
                             widthForFont(*this, kAutoScrollSpeed));
    }
}

void ChordRow::cancelMove()
{
    drag_ = {};
    showHint();
    repaint();
}

void ChordRow::updateLanding()
{
    drag_.landing.reset();
    if (drag_.kind != DragKind::Move || !drag_.drop || replacedSlot())
    {
        return;
    }
    auto landed = model_.section;
    auto placed = placeDragged(landed, drag_.dragged, *drag_.drop, drag_.copying, model_.songMeter);
    if (!placed)
    {
        return;
    }
    drag_.landing = Landing{.layout = layoutChordRow(landed, model_.songMeter, gridStepBeats(), rowScale(),
                                                     static_cast<float>(visibleWidth_)),
                            .placed = std::move(*placed)};
}

const ChordRowLayout& ChordRow::shownLayout() const
{
    return drag_.landing ? drag_.landing->layout : layout_;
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
    else if (finished.isSeveral())
    {
        selectAndAudition(finished.slot);
    }
    refreshHover();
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
    if (finished.isSeveral())
    {
        finishSeveralMove(finished);
        return;
    }
    const auto& place = finished.copying ? callbacks_.copied : callbacks_.moved;
    if (const auto landed = place(finished.slot, *finished.drop))
    {
        select(*landed);
    }
}

void ChordRow::finishSeveralMove(const Drag& finished)
{
    const auto& place = finished.copying ? callbacks_.copiedSeveral : callbacks_.movedSeveral;
    if (const auto first = place(finished.dragged, *finished.drop))
    {
        selectRange(*first, finished.dragged.size());
    }
}

void ChordRow::keepSelectionWithinSlots()
{
    changeSelection([count = model_.section.slots.size()](ChordSelection& selection) { selection.keepWithin(count); });
}

bool ChordRow::canType(const std::size_t index) const
{
    const auto count = model_.section.slots.size();
    return index < count || (index == count && !sketch::isFull(model_.section));
}

juce::Rectangle<float> ChordRow::typedBlockBounds(const std::size_t index) const
{
    return index < layout_.blocks.size() ? blockBounds(index) : ghostBounds();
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
    // The field's lit edge goes in the gap under the block, so its well covers the block.
    const auto bounds = field.withHeight(field.getHeight() + Metrics::kOutlineWidth);
    const auto nameArea = blockNameArea(block, nameRoom(block).sidePadding).translated(-field.getX(), -field.getY());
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

std::optional<ChordRow::Playhead> ChordRow::playhead() const
{
    if (!playheadBeats_)
    {
        return std::nullopt;
    }
    const float x = xAt(layout_, *playheadBeats_);
    const float top = rulerArea().getY();
    return Playhead{.line = {leftInside(*this, x, kPlayheadWidth), top, kPlayheadWidth, gridArea().getBottom() - top},
                    .head = {leftInside(*this, x, kPlayheadHeadWidth), top, kPlayheadHeadWidth, kPlayheadHeadHeight}};
}

void ChordRow::repaintPlayhead()
{
    if (const auto shown = playhead())
    {
        repaint(shown->line.getUnion(shown->head).expanded(1.0f, 0.0f).getSmallestIntegerContainer());
    }
}

juce::Rectangle<float> ChordRow::blockNameArea(const juce::Rectangle<float> block, const float sidePadding) const
{
    return block.reduced(sidePadding, 0.0f)
        .withTrimmedTop(scaledLength(*this, Metrics::kChordBlockPadding))
        .withHeight(scaledLength(*this, Metrics::kChordBlockNameHeight));
}

} // namespace guitarcomposer::plugin
