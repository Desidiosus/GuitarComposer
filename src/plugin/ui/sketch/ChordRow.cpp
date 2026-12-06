// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/ChordRow.h"

#include "engine/analysis/Beats.h"
#include "plugin/ScrollRange.h"
#include "plugin/sketch/ChordPlacement.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/sketch/ChordColours.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kHintLabel = "Chords";
constexpr auto kRowHint = "Click a chord to hear it. Press Enter or right-click to type a new one. Drag to move it. "
                          "Alt-drag to copy it or replace another chord.";
constexpr auto kAddHint = "Click to add a bar of rest. Press Enter to type a chord into it.";
constexpr auto kEndEdgeHint = "Drag to change how long the chord lasts.";
constexpr auto kStartEdgeHint = "Drag to change where the chord starts. The chord before it gets longer or shorter.";
constexpr auto kTypingHint =
    "Type a chord, like Am7 or D/F♯. Press Enter or click anywhere to keep it, or Tab to go on to the next one.";
constexpr auto kTypeChordItem = "Type chord";
constexpr auto kDeleteItem = "Delete";
constexpr std::int32_t kTypeChordId = 1;
constexpr std::int32_t kDeleteId = 2;

constexpr float kBlockInset = 2.0f;
constexpr float kPlayheadWidth = 2.0f;
constexpr float kPlayheadHeadWidth = 10.0f;
constexpr float kPlayheadHeadHeight = 7.0f;
constexpr float kGapSpread = 3.0f;
constexpr float kSelectionWidth = 2.0f;
constexpr float kEndLineWidth = 2.0f;
constexpr float kBarLineWidth = 2.0f;
constexpr std::int32_t kGhostPlusSize = 11;
constexpr float kAddButtonPlusSize = 8.0f;
constexpr float kPlusLineWidth = 1.5f;
constexpr float kAddButtonMinScale = 1.1f;
constexpr float kRulerTextInset = 5.0f;
constexpr float kGhostFillAlpha = 0.35f;
constexpr float kHotGhostFillAlpha = 0.6f;
constexpr float kFadedFillShare = 0.4f;
constexpr float kLiftHeight = 6.0f;
constexpr float kLandingLineWidth = 2.0f;
constexpr std::int32_t kAutoScrollEdge = 30;
constexpr std::int32_t kAutoScrollSpeed = 12;
constexpr std::array kChordNameFontSizes{Metrics::kChordNameFontSize, Metrics::kFontSize, Metrics::kSmallFontSize};

float scaledWidth(const juce::Component& component, const std::int32_t width)
{
    return static_cast<float>(widthForFont(component, width));
}

void fillLaneLine(juce::Graphics& g, const PixelGrid& pixels, const juce::Rectangle<float> lane, const float x,
                  const float width)
{
    g.fillRect(lane.withX(pixels.x(x)).withWidth(pixels.size(width)));
}

void strokeDashedInside(const juce::Graphics& g, const juce::Rectangle<float> area, const float cornerRadius,
                        const float lineWidth)
{
    juce::Path outline;
    outline.addRoundedRectangle(area.reduced(lineWidth / 2), cornerRadius - lineWidth / 2);
    strokeDashed(g, outline, lineWidth);
}

void fillPlus(const juce::Graphics& g, const juce::Point<float> centre, const float length, const float thickness,
              const PixelGrid& pixels)
{
    const float arm = pixels.size((length - thickness) / 2);
    const float left = pixels.x(centre.x - thickness / 2);
    const float top = pixels.y(centre.y - thickness / 2);
    const float span = 2 * arm + thickness;
    juce::Path plus;
    plus.addRectangle(left - arm, top, span, thickness);
    plus.addRectangle(left, top - arm, thickness, span);
    g.fillPath(plus);
}

enum class Outline : std::uint8_t
{
    Dashed,
    Solid
};

struct AddMarker
{
    juce::Rectangle<float> area;
    float cornerRadius = Metrics::kCornerRadius;
    Outline outline = Outline::Dashed;
    float plusLineScale = 1.0f;
    float plusLength = 0.0f;
    bool hot = false;
};

void paintAddMarker(juce::Graphics& g, const juce::Component& component, const AddMarker& marker)
{
    const auto& palette = paletteOf(component);
    const auto pixels = pixelGridOf(g, component);
    const auto area = onPixels(pixels, marker.area);
    g.setColour(palette.control.withAlpha(marker.hot ? kHotGhostFillAlpha : kGhostFillAlpha));
    g.fillRoundedRectangle(area, marker.cornerRadius);
    g.setColour(marker.hot ? palette.bone : palette.parchment);
    if (marker.outline == Outline::Solid)
    {
        strokeInside(g, area, marker.cornerRadius, pixels.size(Metrics::kOutlineWidth));
    }
    else
    {
        strokeDashedInside(g, area, marker.cornerRadius, pixels.size(Metrics::kOutlineWidth));
    }
    fillPlus(g, area.getCentre(), marker.plusLength, pixels.size(kPlusLineWidth * marker.plusLineScale), pixels);
}

ChordColours restColours(const Palette& palette)
{
    return {.fill = palette.rosewood,
            .name = palette.parchment,
            .numeral = palette.parchment,
            .outline = palette.restOutline};
}

struct BlockShape
{
    juce::Rectangle<float> area;
    float cornerRadius = 0.0f;
};

BlockShape blockShapeOn(const PixelGrid& pixels, const juce::Rectangle<float> area)
{
    return {.area = onPixels(pixels, area), .cornerRadius = blockCornerRadius(area.getWidth(), Metrics::kCornerRadius)};
}

// The ground-coloured line under the dashes keeps them visible on any fill.
void paintLandingMark(juce::Graphics& g, const juce::Component& component, const juce::Rectangle<float> area)
{
    const auto& palette = paletteOf(component);
    const auto pixels = pixelGridOf(g, component);
    const auto block = blockShapeOn(pixels, area);
    const auto lineWidth = pixels.size(kLandingLineWidth);
    g.setColour(palette.rosewood);
    strokeInside(g, block.area, block.cornerRadius, lineWidth);
    g.setColour(palette.bone);
    strokeDashedInside(g, block.area, block.cornerRadius, lineWidth);
}

ChordColours fadedColours(const Palette& palette, const ChordColours& colours)
{
    return {.fill = palette.well.interpolatedWith(colours.fill, kFadedFillShare),
            .name = palette.bone,
            .numeral = palette.bone,
            .outline = colours.outline};
}

void paintSelectionRing(juce::Graphics& g, const Palette& palette, const BlockShape& block, const bool outside,
                        const PixelGrid& pixels)
{
    const auto ringWidth = pixels.size(kSelectionWidth);
    const auto ring = outside ? block.area.expanded(ringWidth) : block.area;
    const auto ringRadius = outside ? block.cornerRadius + ringWidth : block.cornerRadius;
    g.setColour(palette.selectionRing);
    strokeInside(g, ring, ringRadius, ringWidth);
    g.setColour(palette.rosewood);
    strokeInside(g, ring.reduced(ringWidth), ringRadius - ringWidth, pixels.size(Metrics::kOutlineWidth));
}

juce::Font blockNameFont(const juce::Component& component, const NameSize size, const bool rest)
{
    return scaledFont(component, kChordNameFontSizes[std::to_underlying(size)],
                      rest ? FontWeight::Regular : FontWeight::Bold);
}

void paintTurnedName(juce::Graphics& g, const juce::String& name, const juce::Rectangle<float> block,
                     const float length, const bool cut)
{
    const juce::Graphics::ScopedSaveState saved(g);
    const float top = block.getY() + (block.getHeight() - length) / 2;
    g.addTransform(
        juce::AffineTransform::rotation(juce::MathConstants<float>::halfPi).translated(block.getRight(), top));
    g.drawText(name, juce::Rectangle(0.0f, 0.0f, length, block.getWidth()), juce::Justification::centredLeft, cut);
}

float leftInside(const juce::Component& component, const float centreX, const float width)
{
    return leftInsideRow(centreX - width / 2, width, static_cast<float>(component.getWidth()));
}

Hint hoverHint(const RowTarget& target, const std::vector<SlotText>& slotTexts)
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
    if (selected_ && *selected_ >= model_.section.slots.size())
    {
        select(std::nullopt);
    }
    if (labelsChanged)
    {
        field_.closeUnlessCommitting();
    }
    if (const auto index = field_.index(); index && !canType(*index))
    {
        field_.close();
    }
    if ((sectionChanged || otherSection) && (drag_.kind == DragKind::Move || drag_.kind == DragKind::Pressed))
    {
        cancelMove();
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
        const auto& texts = model_.slotTexts[slot];
        const auto name = textOf(texts.label);
        const bool rest = !model_.section.slots[slot].chord;
        const auto numeral = texts.numeral.empty() ? ShapedNumeral{} : ShapedNumeral(texts.numeral, numeralFont(*this));
        BlockTextWidths widths{.numeral = numeral.width()};
        for (const auto size : kNameSizes)
        {
            widths.name[std::to_underlying(size)] =
                juce::GlyphArrangement::getStringWidth(blockNameFont(*this, size, rest), name);
        }
        blockTexts_.push_back({.name = name, .rest = rest, .widths = widths, .numeral = numeral});
    }
}

NameRoom ChordRow::nameRoom(const juce::Rectangle<float> block) const
{
    const BlockPaddings paddings{.bar = scaledWidth(*this, Metrics::kChordBlockPadding),
                                 .halfBar = scaledWidth(*this, Metrics::kChordBlockHalfBarPadding),
                                 .beat = scaledWidth(*this, Metrics::kChordBlockBeatPadding)};
    return {.blockWidth = block.getWidth(),
            .sidePadding = blockSidePadding(block.getWidth(), layout_.beatWidth, paddings),
            .turnedLength = block.getHeight() - 2 * scaledWidth(*this, Metrics::kChordBlockTurnedPadding),
            .narrowWidth = scaledWidth(*this, Metrics::kChordBlockNarrowWidth),
            .nameMinWidth = scaledWidth(*this, Metrics::kChordBlockNameMinWidth)};
}

void ChordRow::relayout()
{
    const auto beatWidth = static_cast<float>(widthForFont(*this, Metrics::kChordRowBeatWidth));
    layout_ =
        layoutChordRow(model_.section, model_.songMeter, gridStepBeats(), beatWidth, static_cast<float>(visibleWidth_));
    updateLanding();
    setSize(static_cast<std::int32_t>(std::ceil(layout_.width)), preferredHeight());
    if (const auto index = field_.index())
    {
        field_.place(fieldPlacement(*index));
    }
    repaint();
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
    return static_cast<float>(widthForFont(*this, Metrics::kChordRowRulerHeight));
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
    if (hover_.target.hit == RowHit::Gap)
    {
        if (slot + 1 == hover_.target.index)
        {
            area.removeFromRight(kGapSpread);
        }
        else if (slot == hover_.target.index)
        {
            area.removeFromLeft(kGapSpread);
        }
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
    const auto band = position.y < rulerHeight() ? RowBand::Ruler : RowBand::Chords;
    const RowReach reach{.addButton = addButtonSize() / 2,
                         .edge = static_cast<float>(widthForFont(*this, Metrics::kEdgeReach))};
    const auto target = hitAt(layout_, position.x, band, selected_, reach);
    if (target.hit == RowHit::Gap)
    {
        return {.target = target, .offeredGap = target.index};
    }
    const auto offerReach = static_cast<float>(widthForFont(*this, Metrics::kAddButtonOfferReach));
    return {.target = target, .offeredGap = gapAt(layout_, position.x, offerReach)};
}

void ChordRow::refreshHover()
{
    if (hover_.dropping)
    {
        setHover(isDragAndDropActiveIn(*this) ? dropHoverAt(static_cast<float>(getMouseXYRelative().x)) : Hover{});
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
    setHint(*this, hoverHint(hover_.dropping ? RowTarget{} : hover_.target, model_.slotTexts));
}

void ChordRow::select(const std::optional<std::size_t> slot)
{
    if (slot == selected_)
    {
        return;
    }
    selected_ = slot;
    repaint();
    if (callbacks_.selected)
    {
        callbacks_.selected(slot);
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
            select(index);
            showBlockMenu(index);
        }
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
        drag_ = {.kind = DragKind::Pressed, .slot = index};
        beginDragAutoRepeat(Metrics::kAutoScrollMilliseconds);
        select(index);
        if (hasChordAt(index))
        {
            callbacks_.auditioned(index);
        }
        return;
    case RowHit::None:
        select(std::nullopt);
        return;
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
            drag_.kind = DragKind::Move;
            setHover({});
            dragMove(event);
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

bool ChordRow::draggedLeavesRest() const
{
    return sketch::takingLeavesRest(model_.section, drag_.slot);
}

bool ChordRow::keepsDragged() const
{
    return drag_.copying || draggedLeavesRest();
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

void ChordRow::updateDrop(const float x, const bool copying)
{
    const auto drop = slotDropAt(layout_, model_.section, drag_.slot, x, copying);
    if (drop != drag_.drop || copying != drag_.copying)
    {
        drag_.drop = drop;
        drag_.copying = copying;
        updateLanding();
        updateCursor();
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
    const auto place = drag_.copying ? copyToDrop : moveToDrop;
    if (!place(landed, drag_.slot, *drag_.drop))
    {
        return;
    }
    drag_.landing =
        layoutChordRow(landed, model_.songMeter, gridStepBeats(), layout_.beatWidth, static_cast<float>(visibleWidth_));
}

const ChordRowLayout& ChordRow::shownLayout() const
{
    return drag_.landing ? *drag_.landing : layout_;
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
    refreshHover();
    updateCursor();
    repaint();
}

void ChordRow::finishMove(const Drag& finished)
{
    if (!finished.drop)
    {
        return;
    }
    const auto& place = finished.copying ? callbacks_.copied : callbacks_.moved;
    if (const auto landed = place(finished.slot, *finished.drop))
    {
        select(*landed);
    }
}

void ChordRow::showBlockMenu(const std::size_t slot)
{
    auto menu = themedMenu(*this);
    menu.addItem(kTypeChordId, kTypeChordItem);
    menu.addItem(kDeleteId, kDeleteItem);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withMousePosition(),
                       [safe = SafePointer(this), slot](const std::int32_t chosen)
                       {
                           if (safe == nullptr || slot >= safe->model_.section.slots.size())
                           {
                               return;
                           }
                           if (chosen == kTypeChordId)
                           {
                               safe->openField(slot);
                           }
                           else if (chosen == kDeleteId)
                           {
                               safe->callbacks_.deleted(slot);
                           }
                       });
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
    const auto width = std::max(area.getWidth(), static_cast<float>(widthForFont(*this, Metrics::kMinTypingWidth)));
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
    const auto count = model_.section.slots.size();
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
    if (!selected_)
    {
        if (count > 0 && (key == juce::KeyPress::leftKey || key == juce::KeyPress::rightKey))
        {
            selectAndShow(key == juce::KeyPress::leftKey ? count - 1 : 0);
            return true;
        }
        return false;
    }
    if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey)
    {
        callbacks_.deleted(*selected_);
        return true;
    }
    if (key == juce::KeyPress::returnKey)
    {
        openField(*selected_);
        return true;
    }
    if (key == juce::KeyPress::leftKey)
    {
        selectAndShow(*selected_ > 0 ? *selected_ - 1 : 0);
        return true;
    }
    if (key == juce::KeyPress::rightKey)
    {
        selectAndShow(std::min(*selected_ + 1, count - 1));
        return true;
    }
    return false;
}

void ChordRow::paint(juce::Graphics& g)
{
    paintLane(g);
    paintRuler(g);
    paintBlocks(g);
    paintGhost(g);
    paintAddButton(g);
    paintMove(g);
    paintResizeLabel(g);
    paintPlayhead(g);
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

void ChordRow::paintPlayhead(juce::Graphics& g) const
{
    if (const auto shown = playhead())
    {
        const auto pixels = pixelGridOf(g, *this);
        const auto line = shown->line.withX(pixels.x(shown->line.getX())).withWidth(pixels.size(kPlayheadWidth));
        const auto head = shown->head.translated(line.getX() - shown->line.getX(), 0.0f);
        juce::Path triangle;
        triangle.addTriangle(head.getTopLeft(), head.getTopRight(), {head.getCentreX(), head.getBottom()});
        g.setColour(paletteOf(*this).amber);
        g.fillRect(line);
        g.fillPath(triangle);
    }
}

void ChordRow::paintMove(juce::Graphics& g) const
{
    if (drag_.kind != DragKind::Move || drag_.slot >= layout_.blocks.size())
    {
        return;
    }
    const bool blocked = isMoveBlocked();
    if (!blocked && !replacedSlot())
    {
        paintLandingMark(
            g, *this, drag_.landing ? spanBounds(drag_.landing->blocks[drag_.drop->index]) : blockBounds(drag_.slot));
    }
    paintLifted(g);
    if (blocked)
    {
        paintBlockedInsert(g, boundaryX(layout_, drag_.drop->index));
    }
}

void ChordRow::paintLifted(juce::Graphics& g) const
{
    const juce::Graphics::ScopedSaveState saved(g);
    const auto pixels = pixelGridOf(g, *this);
    g.addTransform(juce::AffineTransform::translation(snappedToPixel(drag_.liftOffset, 0.0f, pixels.scale),
                                                      -snappedToPixel(kLiftHeight, 0.0f, pixels.scale)));
    paintBlock(g, drag_.slot, blockBounds(drag_.slot), BlockLook::Lifted);
}

bool ChordRow::isDragSource(const std::size_t slot) const
{
    return drag_.kind == DragKind::Move && drag_.slot == slot;
}

void ChordRow::paintResizeLabel(juce::Graphics& g) const
{
    if (!isResizing() || drag_.slot >= layout_.blocks.size())
    {
        return;
    }
    const auto& section = model_.section;
    const auto text = textOf(
        lengthLabel(section.slots[drag_.slot].lengthBeats, sketch::oneBarAt(section, drag_.slot, model_.songMeter)));

    const auto& palette = paletteOf(*this);
    const auto pixels = pixelGridOf(g, *this);
    const auto font = smallFont(*this);
    const auto width = static_cast<float>(textWidth(font, text)) + 2 * scaledWidth(*this, Metrics::kLengthLabelPadding);
    const auto height = scaledWidth(*this, Metrics::kLengthLabelHeight);
    const auto block = spanBounds(layout_.blocks[drag_.slot]);
    const auto dragged = drag_.kind == DragKind::ResizeStart ? RowEdge::Start : RowEdge::End;
    const auto left = lengthLabelLeft({.left = block.getX(), .width = block.getWidth()}, dragged, width,
                                      static_cast<float>(getWidth()));
    const auto area = onPixels(pixels, {left, (rulerHeight() - height) / 2, width, height});
    juce::Path body;
    body.addRoundedRectangle(area.reduced(Metrics::kOutlineWidth / 2),
                             Metrics::kControlRadius - Metrics::kOutlineWidth / 2);
    paintPopupBody(g, palette, body);
    g.setColour(palette.bone);
    g.setFont(font);
    g.drawText(text, area, juce::Justification::centred, false);
}

void ChordRow::paintLane(juce::Graphics& g) const
{
    const juce::Graphics::ScopedSaveState saved(g);
    const auto pixels = pixelGridOf(g, *this);
    const auto area = gridArea();
    juce::Path lane;
    lane.addRoundedRectangle(area, Metrics::kChordLaneRadius);
    g.reduceClipRegion(lane);
    const auto& palette = paletteOf(*this);
    g.setColour(palette.well);
    g.fillRect(area);
    const auto clip = g.getClipBounds().toFloat();
    const auto lines = linesBetween(layout_, clip.getX() - kBarLineWidth, clip.getRight());
    g.setColour(palette.gridLine);
    for (const auto& line : lines)
    {
        if (line.bar == 0)
        {
            fillLaneLine(g, pixels, area, line.x, Metrics::kOutlineWidth);
        }
    }
    paintPastEnd(g);
    const auto sectionEnd = shownLayout().sectionEnd;
    for (const auto& line : lines)
    {
        if (line.bar > 0)
        {
            g.setColour(line.x < sectionEnd ? palette.focus : palette.pastSectionBarLine);
            fillLaneLine(g, pixels, area, line.x, kBarLineWidth);
        }
    }
    paintSectionEnd(g);
}

void ChordRow::paintRuler(juce::Graphics& g) const
{
    const auto& palette = paletteOf(*this);
    const auto font = smallFont(*this);
    g.setColour(palette.parchment);
    g.setFont(font);
    const auto ruler = rulerArea();
    const auto numberWidth = layout_.beatWidth * 2;
    const auto addButton = addButtonBounds();
    for (const auto clip = g.getClipBounds().toFloat();
         const auto& [x, bar] : linesBetween(layout_, clip.getX() - kRulerTextInset - numberWidth, clip.getRight()))
    {
        if (bar == 0)
        {
            continue;
        }
        const auto number = juce::String(bar);
        const auto area = ruler.withX(x + kRulerTextInset).withWidth(numberWidth);
        if (addButton && addButton->intersects(area.withWidth(static_cast<float>(textWidth(font, number)))))
        {
            continue;
        }
        g.drawText(number, area, juce::Justification::centredLeft, false);
    }
}

void ChordRow::paintPastEnd(juce::Graphics& g) const
{
    const auto pixels = pixelGridOf(g, *this);
    g.setColour(paletteOf(*this).pastSectionShade);
    g.fillRect(gridArea().withLeft(pixels.x(shownLayout().sectionEnd)));
}

void ChordRow::paintSectionEnd(juce::Graphics& g) const
{
    if (!model_.section.slots.empty())
    {
        g.setColour(paletteOf(*this).bone);
        fillLaneLine(g, pixelGridOf(g, *this), gridArea(), shownLayout().sectionEnd, kEndLineWidth);
    }
}

std::optional<juce::Rectangle<float>> ChordRow::shownBlockBounds(const std::size_t slot) const
{
    if (!drag_.landing)
    {
        return blockBounds(slot);
    }
    if (slot == drag_.slot && !keepsDragged())
    {
        return std::nullopt;
    }
    return spanBounds(drag_.landing->blocks[indexAfterMove(slot, drag_.slot, drag_.drop->index, keepsDragged())]);
}

void ChordRow::paintBlocks(juce::Graphics& g) const
{
    for (std::size_t slot = 0; slot < layout_.blocks.size(); ++slot)
    {
        const auto area = shownBlockBounds(slot);
        if (!area || !g.clipRegionIntersects(area->expanded(kSelectionWidth).getSmallestIntegerContainer()))
        {
            continue;
        }
        const bool replaced = slot == replacedSlot();
        const bool faded = (isDragSource(slot) && !drag_.copying) || (replaced && hasChordAt(slot));
        paintBlock(g, slot, *area, faded ? BlockLook::Faded : BlockLook::Normal);
        if (replaced)
        {
            paintLandingMark(g, *this, *area);
        }
    }
}

void ChordRow::paintBlock(juce::Graphics& g, const std::size_t slot, const juce::Rectangle<float> area,
                          const BlockLook look) const
{
    const auto& palette = paletteOf(*this);
    const auto pixels = pixelGridOf(g, *this);
    const auto block = blockShapeOn(pixels, area);
    if (look == BlockLook::Lifted)
    {
        fillLiftedEdge(g, palette, block.area, block.cornerRadius, pixels.size(Metrics::kLiftedEdgeWidth));
    }
    const bool rest = !model_.section.slots[slot].chord;
    auto colours = rest ? restColours(palette) : chordColours(palette, model_.slotTexts[slot].fit);
    if (look == BlockLook::Faded)
    {
        colours = fadedColours(palette, colours);
    }
    const bool ringed = look == BlockLook::Normal && selected_ == slot && !isDragSource(slot);
    g.setColour(colours.fill);
    g.fillRoundedRectangle(block.area, block.cornerRadius);
    if (colours.outline && !ringed)
    {
        g.setColour(*colours.outline);
        strokeInside(g, block.area, block.cornerRadius, pixels.size(Metrics::kOutlineWidth));
    }
    const auto room = nameRoom(block.area);
    paintBlockText(g, slot, block.area, room, colours.name, colours.numeral);

    if (ringed)
    {
        paintSelectionRing(g, palette, block, hasRingOutside(room.blockWidth, room.narrowWidth), pixels);
    }
}

juce::Rectangle<float> ChordRow::blockNameArea(const juce::Rectangle<float> block, const float sidePadding) const
{
    return block.reduced(sidePadding, 0.0f)
        .withTrimmedTop(scaledWidth(*this, Metrics::kChordBlockPadding))
        .withHeight(scaledWidth(*this, Metrics::kChordBlockNameHeight));
}

void ChordRow::paintBlockText(juce::Graphics& g, const std::size_t slot, const juce::Rectangle<float> area,
                              const NameRoom& room, const juce::Colour nameColour,
                              const juce::Colour numeralColour) const
{
    const auto& text = blockTexts_[slot];
    const auto fit = fitName(room, text.widths);
    if (!fit)
    {
        return;
    }
    g.setColour(nameColour);
    g.setFont(blockNameFont(*this, fit->size, text.rest));
    if (fit->turned)
    {
        paintTurnedName(g, text.name, area, room.turnedLength, fit->cut);
        return;
    }
    const auto nameArea = blockNameArea(area, room.sidePadding);
    g.drawText(text.name, nameArea, juce::Justification::centredLeft, fit->cut);
    if (fit->numeral)
    {
        const auto numeralTop = nameArea.getBottom() + scaledWidth(*this, Metrics::kChordBlockNumeralGap);
        g.setColour(numeralColour);
        text.numeral.paint(g,
                           nameArea.withY(numeralTop).withHeight(scaledWidth(*this, Metrics::kChordBlockNumeralHeight)),
                           juce::Justification::centredLeft);
    }
}

void ChordRow::paintGhost(juce::Graphics& g) const
{
    if (const auto& ghost = shownLayout().ghost)
    {
        paintAddMarker(g, *this,
                       {.area = spanBounds(*ghost),
                        .plusLength = scaledWidth(*this, kGhostPlusSize),
                        .hot = hover_.target.hit == RowHit::Ghost});
    }
}

bool ChordRow::isMoveBlocked() const
{
    return drag_.kind == DragKind::Move && drag_.drop &&
           isDropBlocked(model_.section, drag_.slot, *drag_.drop, drag_.copying);
}

std::optional<juce::Rectangle<float>> ChordRow::addButtonBounds() const
{
    if (hover_.offeredGap)
    {
        return insertButtonBounds(boundaryX(layout_, *hover_.offeredGap));
    }
    if (isMoveBlocked())
    {
        return insertButtonBounds(boundaryX(layout_, drag_.drop->index));
    }
    return std::nullopt;
}

void ChordRow::paintAddButton(juce::Graphics& g) const
{
    if (!hover_.offeredGap)
    {
        return;
    }
    const auto x = boundaryX(layout_, *hover_.offeredGap);
    if (hover_.dropping && sketch::isFull(model_.section))
    {
        paintBlockedInsert(g, x);
        return;
    }
    const auto& palette = paletteOf(*this);
    const auto pixels = pixelGridOf(g, *this);
    const auto button = fillInsertButton(g, x);
    const auto scale = addButtonScale();
    const bool hot = hover_.target.hit == RowHit::Gap;
    g.setColour(hot ? palette.bone : palette.parchment);
    paintInsertLine(g, x, button.getBottom(), hot ? kBarLineWidth : Metrics::kOutlineWidth);
    paintAddMarker(g, *this,
                   {.area = button,
                    .cornerRadius = insertButtonRadius(pixels),
                    .outline = Outline::Solid,
                    .plusLineScale = scale,
                    .plusLength = std::round(kAddButtonPlusSize * scale),
                    .hot = hot});
}

juce::Rectangle<float> ChordRow::fillInsertButton(juce::Graphics& g, const float x) const
{
    const auto pixels = pixelGridOf(g, *this);
    const auto button = onPixels(pixels, insertButtonBounds(x));
    g.setColour(paletteOf(*this).rosewood);
    g.fillRoundedRectangle(button, insertButtonRadius(pixels));
    return button;
}

float ChordRow::insertButtonRadius(const PixelGrid& pixels) const
{
    return pixels.size(Metrics::kControlRadius * addButtonScale());
}

void ChordRow::paintBlockedInsert(juce::Graphics& g, const float x) const
{
    const auto button = fillInsertButton(g, x);
    g.setColour(paletteOf(*this).errorRed);
    paintInsertLine(g, x, button.getBottom(), kBarLineWidth);
    fillIcon(g, blockIcon(), button);
}

void ChordRow::paintInsertLine(juce::Graphics& g, const float x, const float top, const float width) const
{
    const auto pixels = pixelGridOf(g, *this);
    const auto bottom = pixels.y(gridArea().getBottom() - kBlockInset);
    const auto lineWidth = pixels.size(width);
    const auto left = pixels.x(x + (kBarLineWidth - lineWidth) / 2);
    g.fillRect(juce::Rectangle(left, top, lineWidth, bottom - top));
}

} // namespace guitarcomposer::plugin
