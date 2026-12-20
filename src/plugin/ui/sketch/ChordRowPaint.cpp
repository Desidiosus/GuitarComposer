// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ChordPlacement.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/sketch/ChordColours.h"
#include "plugin/ui/sketch/ChordRow.h"
#include "plugin/ui/sketch/ChordRowStyle.h"

#include <algorithm>
#include <cmath>

namespace guitarcomposer::plugin
{

namespace
{

constexpr float kSelectionWidth = 2.0f;
constexpr float kEndLineWidth = 2.0f;
constexpr std::int32_t kGhostPlusSize = 11;
constexpr float kAddButtonPlusSize = 8.0f;
constexpr float kPlusLineWidth = 1.5f;
constexpr float kRulerTextInset = 5.0f;
constexpr float kGhostFillAlpha = 0.35f;
constexpr float kHotGhostFillAlpha = 0.6f;
constexpr float kFadedFillShare = 0.4f;
constexpr float kLiftHeight = 6.0f;
constexpr float kLandingLineWidth = 2.0f;
constexpr std::int32_t kSignThickWidth = 5;
constexpr std::int32_t kSignThinWidth = 2;
constexpr std::int32_t kSignDotSize = 5;
constexpr std::int32_t kSignPartGap = 3;
constexpr std::int32_t kSignLineInset = 2;
constexpr std::int32_t kSignDotSpacing = 17;

struct SignParts
{
    float thickLeft = 0.0f;
    float thinLeft = 0.0f;
    float dotsLeft = 0.0f;
};

struct SignSizes
{
    float thick = 0.0f;
    float thin = 0.0f;
    float dot = 0.0f;
    float gap = 0.0f;
    float lineInset = 0.0f;
    float dotSpacing = 0.0f;

    [[nodiscard]] float glyphWidth() const { return thick + gap + thin + gap + dot; }
};

SignSizes signSizesOf(const juce::Component& component)
{
    return {.thick = scaledLength(component, kSignThickWidth),
            .thin = scaledLength(component, kSignThinWidth),
            .dot = scaledLength(component, kSignDotSize),
            .gap = scaledLength(component, kSignPartGap),
            .lineInset = scaledLength(component, kSignLineInset),
            .dotSpacing = scaledLength(component, kSignDotSpacing)};
}

SignParts signPartsOf(const SignKind kind, const float left, const SignSizes& sizes)
{
    if (kind == SignKind::RepeatStart)
    {
        const float thinLeft = left + sizes.thick + sizes.gap;
        return {.thickLeft = left, .thinLeft = thinLeft, .dotsLeft = thinLeft + sizes.thin + sizes.gap};
    }
    const float thinLeft = left + sizes.dot + sizes.gap;
    return {.thickLeft = thinLeft + sizes.thin + sizes.gap, .thinLeft = thinLeft, .dotsLeft = left};
}

void fillSignDots(const juce::Graphics& g, const PixelGrid& pixels, const juce::Rectangle<float> lane, const float x,
                  const SignSizes& sizes)
{
    const float size = pixels.size(sizes.dot);
    for (const float offset : {-sizes.dotSpacing / 2, sizes.dotSpacing / 2})
    {
        g.fillEllipse(pixels.x(x), pixels.y(lane.getCentreY() + offset - sizes.dot / 2), size, size);
    }
}

void fillLaneLine(const juce::Graphics& g, const PixelGrid& pixels, const juce::Rectangle<float> lane, const float x,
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

void paintTurnedName(juce::Graphics& g, const juce::String& name, const juce::Rectangle<float> block,
                     const float length, const bool cut)
{
    const juce::Graphics::ScopedSaveState saved(g);
    const float top = block.getY() + (block.getHeight() - length) / 2;
    g.addTransform(
        juce::AffineTransform::rotation(juce::MathConstants<float>::halfPi).translated(block.getRight(), top));
    g.drawText(name, juce::Rectangle(0.0f, 0.0f, length, block.getWidth()), juce::Justification::centredLeft, cut);
}

} // namespace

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
        for (std::size_t position = 0; position < drag_.dragged.size(); ++position)
        {
            paintLandingMark(g, *this,
                             drag_.landing
                                 ? spanBounds(drag_.landing->layout.blocks[drag_.landing->placed.first + position])
                                 : blockBounds(drag_.dragged[position]));
        }
    }
    paintLifted(g);
    if (blocked)
    {
        paintBlockedInsert(g, insertX(layout_, *drag_.drop));
    }
}

void ChordRow::paintLifted(juce::Graphics& g) const
{
    const juce::Graphics::ScopedSaveState saved(g);
    const auto pixels = pixelGridOf(g, *this);
    g.addTransform(juce::AffineTransform::translation(snappedToPixel(drag_.liftOffset, 0.0f, pixels.scale),
                                                      -snappedToPixel(kLiftHeight, 0.0f, pixels.scale)));
    const auto spans = liftedSpans(layout_, drag_.dragged, drag_.slot);
    for (std::size_t position = 0; position < spans.size(); ++position)
    {
        paintBlock(g, drag_.dragged[position], spanBounds(spans[position]), BlockLook::Lifted);
    }
}

bool ChordRow::isDragSource(const std::size_t slot) const
{
    return drag_.kind == DragKind::Move && std::ranges::binary_search(drag_.dragged, slot);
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
    const auto width =
        static_cast<float>(textWidth(font, text)) + 2 * scaledLength(*this, Metrics::kLengthLabelPadding);
    const auto height = scaledLength(*this, Metrics::kLengthLabelHeight);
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
    const auto lines = linesBetween(shownLayout(), clip.getX() - kBarLineWidth, clip.getRight());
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
        if (line.bar > 0 && !signReplacesLineAt(shownLayout(), line.x))
        {
            g.setColour(line.x < sectionEnd ? palette.focus : palette.pastSectionBarLine);
            fillLaneLine(g, pixels, area, line.x, kBarLineWidth);
        }
    }
    paintSectionEnd(g);
    paintRepeatSigns(g, area);
}

void ChordRow::paintRepeatSigns(juce::Graphics& g, const juce::Rectangle<float> lane) const
{
    const auto& layout = shownLayout();
    const auto pixels = pixelGridOf(g, *this);
    const auto sizes = signSizesOf(*this);
    const auto linesLane =
        juce::Rectangle<float>::leftTopRightBottom(lane.getX(), pixels.y(lane.getY() + sizes.lineInset),
                                                   lane.getRight(), pixels.y(lane.getBottom() - sizes.lineInset));
    g.setColour(paletteOf(*this).bone);
    for (const auto& sign : layout.signs)
    {
        const auto left = sign.left + (layout.signWidth - sizes.glyphWidth()) / 2 + signOffsetX(sign);
        const auto parts = signPartsOf(sign.kind, left, sizes);
        fillLaneLine(g, pixels, linesLane, parts.thickLeft, sizes.thick);
        fillLaneLine(g, pixels, linesLane, parts.thinLeft, sizes.thin);
        fillSignDots(g, pixels, lane, parts.dotsLeft, sizes);
    }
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
         const auto& [x, bar] :
         linesBetween(shownLayout(), clip.getX() - kRulerTextInset - numberWidth, clip.getRight()))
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
    if (const auto& layout = shownLayout();
        !model_.section.slots.empty() && !signReplacesLineAt(layout, layout.sectionEnd))
    {
        g.setColour(paletteOf(*this).bone);
        fillLaneLine(g, pixelGridOf(g, *this), gridArea(), layout.sectionEnd, kEndLineWidth);
    }
}

std::optional<juce::Rectangle<float>> ChordRow::shownBlockBounds(const std::size_t slot) const
{
    if (!drag_.landing)
    {
        return blockBounds(slot);
    }
    const auto removed = removedByDrop();
    if (std::ranges::binary_search(removed, slot))
    {
        return std::nullopt;
    }
    const auto& placed = drag_.landing->placed;
    const auto landed = indexAfterDrop(slot, removed, placed.first, drag_.dragged.size());
    return spanBounds(drag_.landing->layout.blocks[indexAfterRests(landed, placed.rests)]);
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
    paintLandingRests(g);
}

void ChordRow::paintLandingRests(juce::Graphics& g) const
{
    if (!drag_.landing)
    {
        return;
    }
    const auto colours = restColours(paletteOf(*this));
    for (const auto rest : drag_.landing->placed.rests)
    {
        paintBlockFace(g, spanBounds(drag_.landing->layout.blocks[rest]), BlockLook::Normal, colours, restText_, false);
    }
}

void ChordRow::paintBlock(juce::Graphics& g, const std::size_t slot, const juce::Rectangle<float> area,
                          const BlockLook look) const
{
    const auto& palette = paletteOf(*this);
    const bool rest = !model_.section.slots[slot].chord;
    auto colours = rest ? restColours(palette) : chordColours(palette, model_.slotTexts[slot].fit);
    if (look == BlockLook::Faded)
    {
        colours = fadedColours(palette, colours);
    }
    const bool ringed = look == BlockLook::Normal && selection_.contains(slot) && !isDragSource(slot);
    paintBlockFace(g, area, look, colours, blockTexts_[slot], ringed);
}

void ChordRow::paintBlockFace(juce::Graphics& g, const juce::Rectangle<float> area, const BlockLook look,
                              const ChordColours& colours, const BlockText& text, const bool ringed) const
{
    const auto& palette = paletteOf(*this);
    const auto pixels = pixelGridOf(g, *this);
    const auto block = blockShapeOn(pixels, area);
    if (look == BlockLook::Lifted)
    {
        fillLiftedEdge(g, palette, block.area, block.cornerRadius, pixels.size(Metrics::kLiftedEdgeWidth));
    }
    g.setColour(colours.fill);
    g.fillRoundedRectangle(block.area, block.cornerRadius);
    if (colours.outline && !ringed)
    {
        g.setColour(*colours.outline);
        strokeInside(g, block.area, block.cornerRadius, pixels.size(Metrics::kOutlineWidth));
    }
    const auto room = nameRoom(block.area);
    paintBlockText(g, text, block.area, room, colours.name, colours.numeral);

    if (ringed)
    {
        paintSelectionRing(g, palette, block, hasRingOutside(room.blockWidth, room.narrowWidth), pixels);
    }
}

void ChordRow::paintBlockText(juce::Graphics& g, const BlockText& text, const juce::Rectangle<float> area,
                              const NameRoom& room, const juce::Colour nameColour,
                              const juce::Colour numeralColour) const
{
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
        const auto numeralTop = nameArea.getBottom() + scaledLength(*this, Metrics::kChordBlockNumeralGap);
        g.setColour(numeralColour);
        text.numeral.paint(
            g, nameArea.withY(numeralTop).withHeight(scaledLength(*this, Metrics::kChordBlockNumeralHeight)),
            juce::Justification::centredLeft);
    }
}

void ChordRow::paintGhost(juce::Graphics& g) const
{
    if (const auto& ghost = shownLayout().ghost)
    {
        paintAddMarker(g, *this,
                       {.area = spanBounds(*ghost),
                        .plusLength = scaledLength(*this, kGhostPlusSize),
                        .hot = hover_.target.hit == RowHit::Ghost});
    }
}

bool ChordRow::isMoveBlocked() const
{
    if (drag_.kind != DragKind::Move || !drag_.drop)
    {
        return false;
    }
    return isDropBlocked(model_.section, drag_.dragged, *drag_.drop, drag_.copying);
}

std::optional<juce::Rectangle<float>> ChordRow::addButtonBounds() const
{
    if (const auto& offered = hover_.offered)
    {
        return insertButtonBounds(insertX(layout_, *offered));
    }
    if (isMoveBlocked())
    {
        return insertButtonBounds(insertX(layout_, *drag_.drop));
    }
    return std::nullopt;
}

void ChordRow::paintAddButton(juce::Graphics& g) const
{
    const auto& offered = hover_.offered;
    if (!offered)
    {
        return;
    }
    const auto x = insertX(layout_, *offered);
    if (hover_.incomingDrag != IncomingDrag::None && sketch::isFull(model_.section))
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

void ChordRow::paintInsertLine(const juce::Graphics& g, const float x, const float top, const float width) const
{
    const auto pixels = pixelGridOf(g, *this);
    const auto bottom = pixels.y(gridArea().getBottom() - kBlockInset);
    const auto lineWidth = pixels.size(width);
    const auto left = pixels.x(x + (kBarLineWidth - lineWidth) / 2);
    g.fillRect(juce::Rectangle(left, top, lineWidth, bottom - top));
}

} // namespace guitarcomposer::plugin
