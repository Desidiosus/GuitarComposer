// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/Slots.h"
#include "plugin/chords/ChordPlacement.h"
#include "plugin/chords/RepeatHint.h"
#include "plugin/ui/Depth.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/chords/ChordColours.h"
#include "plugin/ui/chords/ChordRow.h"
#include "plugin/ui/chords/ChordRowStyle.h"
#include "plugin/ui/components/ButtonState.h"
#include "plugin/ui/components/IconButton.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr float kEndLineWidth = 2.0f;
constexpr std::int32_t kAddBlockButtonPlusSize = 11;
constexpr float kInsertButtonPlusSize = 8.0f;
constexpr float kPlusLineWidth = 1.5f;
constexpr float kPlusButtonFillAlpha = 0.35f;
constexpr float kHoveredPlusButtonFillAlpha = 0.6f;
constexpr float kFadedFillMix = 0.4f;
constexpr float kDraggedOffsetY = 6.0f;
constexpr float kDropOutlineWidth = 2.0f;
constexpr std::int32_t kSignThickWidth = 5;
constexpr std::int32_t kSignThinWidth = 2;
constexpr std::int32_t kSignDotSize = 5;
constexpr std::int32_t kSignPartGap = 3;
constexpr std::int32_t kSignLineInset = 2;
constexpr std::int32_t kSignDotSpacing = 17;
constexpr float kEndingBracketTopInset = 1.0f;
constexpr float kEndingBracketInsertButtonGap = 2.0f;
constexpr float kRemovedBracketAlpha = 0.4f;
constexpr float kBarErrorLineWidth = 2.0f;
constexpr float kBarErrorLineGap = 1.0f;
constexpr std::int32_t kBarErrorIconSize = 16;
constexpr float kErrorSymbolFraction = 0.875f;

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

void drawSignDots(const juce::Graphics& g, const PixelGrid& pixels, const juce::Rectangle<float> lane, const float x,
                  const SignSizes& sizes)
{
    const float size = pixels.size(sizes.dot);
    for (const float offset : {-sizes.dotSpacing / 2, sizes.dotSpacing / 2})
    {
        g.fillEllipse(pixels.x(x), pixels.y(lane.getCentreY() + offset - sizes.dot / 2), size, size);
    }
}

void paintVerticalLine(const juce::Graphics& g, const PixelGrid& pixels, const juce::Rectangle<float> area,
                       const float x, const float width)
{
    g.fillRect(area.withX(pixels.x(x)).withWidth(pixels.size(width)));
}

void paintVerticalLineCentredOn(const juce::Graphics& g, const PixelGrid& pixels, const juce::Rectangle<float> area,
                                const float centreX, const float width)
{
    paintVerticalLine(g, pixels, area, centreX - width / 2, width);
}

void drawSign(const juce::Graphics& g, const PixelGrid& pixels, const SignKind kind, const juce::Rectangle<float> area,
              const SignSizes& sizes)
{
    const auto lineArea =
        juce::Rectangle<float>::leftTopRightBottom(area.getX(), pixels.y(area.getY() + sizes.lineInset),
                                                   area.getRight(), pixels.y(area.getBottom() - sizes.lineInset));
    const auto parts = signPartsOf(kind, area.getX() + signGlyphInset(area.getWidth(), sizes.glyphWidth()), sizes);
    paintVerticalLine(g, pixels, lineArea, parts.thickLeft, sizes.thick);
    paintVerticalLine(g, pixels, lineArea, parts.thinLeft, sizes.thin);
    drawSignDots(g, pixels, area, parts.dotsLeft, sizes);
}

enum class BracketEnd : std::uint8_t
{
    Closed,
    Open
};

struct DrawnBracket
{
    juce::Rectangle<float> area;
    float labelLeft = 0.0f;
    BracketEnd end = BracketEnd::Closed;
};

void drawEndingBracket(const juce::Graphics& g, const PixelGrid& pixels, const DrawnBracket& bracket,
                       const juce::String& label)
{
    const auto& area = bracket.area;
    const float lineWidth = pixels.size(Metrics::kOutlineWidth);
    const auto outline = juce::Rectangle<float>::leftTopRightBottom(pixels.x(area.getX()), pixels.y(area.getY()),
                                                                    pixels.x(area.getRight()), area.getBottom());
    g.fillRect(outline.withHeight(lineWidth));
    g.fillRect(outline.withWidth(lineWidth));
    if (bracket.end == BracketEnd::Closed)
    {
        g.fillRect(outline.withLeft(outline.getRight() - lineWidth));
    }
    g.drawText(label, area.withLeft(bracket.labelLeft), juce::Justification::centredLeft, false);
}

DrawnBracket drawnBracketIn(const juce::Rectangle<float> area, const BracketEnd end)
{
    return {.area = area, .labelLeft = area.getX() + kRulerTextInset, .end = end};
}

DrawnBracket withStartNextToInsertButton(DrawnBracket bracket, const juce::Rectangle<float> insertButton,
                                         const progression::SegmentSource segmentSource)
{
    const float leftBeforeButton = insertButton.getX() - kEndingBracketInsertButtonGap - Metrics::kOutlineWidth;
    const float leftAfterButton = insertButton.getRight() + kEndingBracketInsertButtonGap;
    const bool insertsInsideEnding = segmentSource == progression::SegmentSource::NextSlot;
    bracket.area.setLeft(insertsInsideEnding ? leftBeforeButton : leftAfterButton);
    bracket.labelLeft = leftAfterButton + kRulerTextInset;
    return bracket;
}

void liftDragged(juce::Graphics& g, const PixelGrid& pixels, const float offsetX)
{
    g.addTransform(juce::AffineTransform::translation(snappedToPixel(offsetX, 0.0f, pixels.scale),
                                                      -snappedToPixel(kDraggedOffsetY, 0.0f, pixels.scale)));
}

juce::Colour fadedOnLane(const Palette& palette, const juce::Colour colour)
{
    return palette.sunken.interpolatedWith(colour, kFadedFillMix);
}

void strokeDashedInside(const juce::Graphics& g, const juce::Rectangle<float> area, const float cornerRadius,
                        const float lineWidth)
{
    juce::Path outline;
    outline.addRoundedRectangle(area.reduced(lineWidth / 2), cornerRadius - lineWidth / 2);
    strokeDashed(g, outline, lineWidth);
}

void drawPlus(const juce::Graphics& g, const juce::Point<float> centre, const float length, const float thickness,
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

struct PlusButton
{
    juce::Rectangle<float> area;
    float cornerRadius = Metrics::kCornerRadius;
    Outline outline = Outline::Dashed;
    float plusLineScale = 1.0f;
    float plusLength = 0.0f;
    bool hovered = false;
    bool enabled = true;
};

void drawPlusButton(juce::Graphics& g, const juce::Component& component, const PlusButton& button)
{
    const auto& palette = paletteOf(component);
    const auto pixels = pixelGridOf(g, component);
    const auto area = snappedToPixels(pixels, button.area);
    const auto fill = palette.control.withAlpha(button.hovered ? kHoveredPlusButtonFillAlpha : kPlusButtonFillAlpha);
    g.setColour(enabledColour(fill, button.enabled));
    g.fillRoundedRectangle(area, button.cornerRadius);
    g.setColour(enabledColour(button.hovered ? palette.text : palette.secondaryText, button.enabled));
    if (button.outline == Outline::Solid)
    {
        strokeInside(g, area, button.cornerRadius, pixels.size(Metrics::kOutlineWidth));
    }
    else
    {
        strokeDashedInside(g, area, button.cornerRadius, pixels.size(Metrics::kOutlineWidth));
    }
    drawPlus(g, area.getCentre(), button.plusLength, pixels.size(kPlusLineWidth * button.plusLineScale), pixels);
}

ChordColours restColours(const Palette& palette)
{
    return {.fill = palette.background,
            .name = palette.secondaryText,
            .numeral = palette.secondaryText,
            .outline = palette.restOutline};
}

struct BlockShape
{
    juce::Rectangle<float> area;
    float cornerRadius = 0.0f;
};

BlockShape blockShapeOn(const PixelGrid& pixels, const juce::Rectangle<float> area)
{
    return {.area = snappedToPixels(pixels, area),
            .cornerRadius = blockCornerRadius(area.getWidth(), Metrics::kCornerRadius)};
}

// The ground-coloured line under the dashes keeps them visible on any fill.
void drawDropOutline(juce::Graphics& g, const juce::Component& component, const juce::Rectangle<float> area)
{
    const auto& palette = paletteOf(component);
    const auto pixels = pixelGridOf(g, component);
    const auto block = blockShapeOn(pixels, area);
    const auto lineWidth = pixels.size(kDropOutlineWidth);
    g.setColour(palette.background);
    strokeInside(g, block.area, block.cornerRadius, lineWidth);
    g.setColour(palette.text);
    strokeDashedInside(g, block.area, block.cornerRadius, lineWidth);
}

ChordColours fadedColours(const Palette& palette, const ChordColours& colours)
{
    return {.fill = fadedOnLane(palette, colours.fill),
            .name = palette.text,
            .numeral = palette.text,
            .outline = colours.outline};
}

ChordColours disabledColours(const ChordColours& colours)
{
    const auto disabled = [](const juce::Colour colour) { return enabledColour(colour, false); };
    return {.fill = disabled(colours.fill),
            .name = disabled(colours.name),
            .numeral = disabled(colours.numeral),
            .hoverFill = disabled(colours.hoverFill),
            .outline = colours.outline.transform(disabled)};
}

void drawBlockSelectionRing(juce::Graphics& g, const Palette& palette, const BlockShape& block, const bool outside,
                            const PixelGrid& pixels)
{
    const auto ringWidth = pixels.size(Metrics::kSelectionRingWidth);
    const auto ring = outside ? block.area.expanded(ringWidth) : block.area;
    paintSelectionRing(g, palette, ring, outside ? block.cornerRadius + ringWidth : block.cornerRadius, pixels);
}

void drawRotatedName(juce::Graphics& g, const juce::String& name, const juce::Rectangle<float> block,
                     const float length, const bool truncated)
{
    const juce::Graphics::ScopedSaveState saved(g);
    const float top = block.getY() + (block.getHeight() - length) / 2;
    g.addTransform(
        juce::AffineTransform::rotation(juce::MathConstants<float>::halfPi).translated(block.getRight(), top));
    g.drawText(name, juce::Rectangle(0.0f, 0.0f, length, block.getWidth()), juce::Justification::centredLeft,
               truncated);
}

} // namespace

void ChordRow::paint(juce::Graphics& g)
{
    drawLane(g);
    drawRuler(g);
    drawBlocks(g);
    drawAddBlockButton(g);
    drawInsertButton(g);
    drawMove(g);
    drawDraggedSign(g);
    drawIncomingChords(g);
    drawResizeLabel(g);
    drawPlayhead(g);
}

void ChordRow::drawPlayhead(juce::Graphics& g) const
{
    if (const auto areas = playhead())
    {
        const auto pixels = pixelGridOf(g, *this);
        const auto line = areas->line.withX(pixels.x(areas->line.getX())).withWidth(pixels.size(kPlayheadWidth));
        const auto head = areas->head.translated(line.getX() - areas->line.getX(), 0.0f);
        juce::Path triangle;
        triangle.addTriangle(head.getTopLeft(), head.getTopRight(), {head.getCentreX(), head.getBottom()});
        g.setColour(paletteOf(*this).accent);
        g.fillRect(line);
        g.fillPath(triangle);
    }
}

void ChordRow::drawMove(juce::Graphics& g) const
{
    if (drag_.kind != DragKind::Move || drag_.slot >= layout_.blocks.size())
    {
        return;
    }
    if (!drag_.rejected && !replacedSlot())
    {
        for (std::size_t position = 0; position < drag_.dragged.size(); ++position)
        {
            drawDropOutline(g, *this,
                            drag_.preview
                                ? spanBounds(drag_.preview->layout.blocks[drag_.preview->droppedSlots.first + position])
                                : blockBounds(drag_.dragged[position]));
        }
    }
    drawDragged(g);
    if (drag_.rejected)
    {
        drawRejectedInsert(g, insertLine(*drag_.insertUnderPointer).centre);
    }
}

void ChordRow::drawDragged(juce::Graphics& g) const
{
    const juce::Graphics::ScopedSaveState saved(g);
    liftDragged(g, pixelGridOf(g, *this), drag_.dragOffsetX);
    const auto spans = draggedSpans(layout_, drag_.dragged, drag_.slot);
    for (std::size_t position = 0; position < spans.size(); ++position)
    {
        drawBlock(g, drag_.dragged[position], spanBounds(spans[position]), BlockLook::Dragged);
    }
}

void ChordRow::drawIncomingChords(juce::Graphics& g) const
{
    if (!incoming_.drop)
    {
        return;
    }
    const auto& preview = incoming_.preview;
    if (!preview)
    {
        drawRejectedInsert(g, insertLine(*incoming_.drop).centre);
        return;
    }
    const auto& palette = paletteOf(*this);
    for (std::size_t position = 0; position < preview->droppedSlots.count; ++position)
    {
        const auto area = spanBounds(preview->layout.blocks[preview->droppedSlots.first + position]);
        const auto colours = fadedColours(palette, chordColours(palette, incoming_.chords[position].text.fit));
        drawBlockFace(g, area, BlockLook::Faded, colours, incoming_.texts[position], false);
        drawDropOutline(g, *this, area);
    }
}

bool ChordRow::isDragSource(const std::size_t slot) const
{
    return drag_.kind == DragKind::Move && std::ranges::binary_search(drag_.dragged, slot);
}

void ChordRow::drawResizeLabel(juce::Graphics& g) const
{
    if (!isResizing() || drag_.slot >= layout_.blocks.size())
    {
        return;
    }
    const auto& section = model_.section;
    const auto text = textOf(lengthLabel(section.slots[drag_.slot].lengthBeats,
                                         progression::barLengthInBeatsAt(section, drag_.slot, model_.songMeter)));

    const auto& palette = paletteOf(*this);
    const auto pixels = pixelGridOf(g, *this);
    const auto font = smallFont(*this);
    const auto width =
        static_cast<float>(textWidth(font, text)) + 2 * scaledLength(*this, Metrics::kLengthLabelPadding);
    const auto height = scaledLength(*this, Metrics::kLengthLabelHeight);
    const auto block = spanBounds(layout_.blocks[drag_.slot]);
    const auto dragged = drag_.kind == DragKind::ResizeStartEdge ? RowEdge::Start : RowEdge::End;
    const auto left = lengthLabelLeft({.left = block.getX(), .width = block.getWidth()}, dragged, width,
                                      static_cast<float>(getWidth()));
    const auto area = snappedToPixels(pixels, {left, (rulerHeight() - height) / 2, width, height});
    juce::Path body;
    body.addRoundedRectangle(area.reduced(Metrics::kOutlineWidth / 2),
                             Metrics::kControlRadius - Metrics::kOutlineWidth / 2);
    paintPopupBody(g, palette, body);
    g.setColour(palette.text);
    g.setFont(font);
    g.drawText(text, area, juce::Justification::centred, false);
}

void ChordRow::drawLane(juce::Graphics& g) const
{
    const juce::Graphics::ScopedSaveState saved(g);
    const auto pixels = pixelGridOf(g, *this);
    const auto area = laneArea();
    juce::Path lane;
    lane.addRoundedRectangle(area, Metrics::kChordLaneRadius);
    g.reduceClipRegion(lane);
    const auto& palette = paletteOf(*this);
    g.setColour(palette.sunken);
    g.fillRect(area);
    const auto clip = g.getClipBounds().toFloat();
    const auto lines = linesBetween(drawnLayout(), clip.getX() - kBarLineWidth, clip.getRight() + kBarLineWidth / 2);
    g.setColour(palette.gridLine);
    for (const auto& line : lines)
    {
        if (!line.barNumber)
        {
            paintVerticalLineCentredOn(g, pixels, area, line.x, Metrics::kOutlineWidth);
        }
    }
    drawPastEnd(g);
    const auto sectionEnd = drawnLayout().sectionEnd;
    for (const auto& line : lines)
    {
        if (line.barNumber && !signReplacesLineAt(drawnLayout(), line.x))
        {
            g.setColour(line.x < sectionEnd ? palette.focus : palette.pastSectionBarLine);
            paintVerticalLineCentredOn(g, pixels, area, line.x, kBarLineWidth);
        }
    }
    drawSectionEnd(g);
    drawRepeatSigns(g);
}

InsertLineSizes ChordRow::insertLineSizes() const
{
    return {.lineWidth = kBarLineWidth,
            .gap = scaledLength(*this, Metrics::kInsertLineGap),
            .blockInset = kBlockInset,
            .signGlyphWidth = signSizesOf(*this).glyphWidth()};
}

InsertLine ChordRow::insertLine(const RowDrop drop) const
{
    return insertLineAt(layout_, drop, insertLineSizes());
}

void ChordRow::drawRepeatSigns(juce::Graphics& g) const
{
    const auto& layout = drawnLayout();
    if (!layout.repeatSigns)
    {
        return;
    }
    const auto& palette = paletteOf(*this);
    const auto pixels = pixelGridOf(g, *this);
    const auto sizes = signSizesOf(*this);
    const auto* signDrag = currentSignDrag();
    for (const auto& sign : layout.repeatSigns->both())
    {
        const bool leftBehind = signDrag && sign.kind == signDrag->from.kind;
        const auto area = signBounds(sign).translated(signOffsetX(sign), 0.0f);
        const RowHit hit{.kind = RowHitKind::Sign, .index = sign.slotIndex};
        drawButtonTile(g, palette, area, {.enabled = !playing_, .highlighted = hover_.hit == hit});
        g.setColour(leftBehind ? fadedOnLane(palette, palette.text) : palette.text);
        drawSign(g, pixels, sign.kind, area, sizes);
    }
}

void ChordRow::drawDraggedSign(juce::Graphics& g) const
{
    const auto* signDrag = currentSignDrag();
    if (signDrag == nullptr)
    {
        return;
    }
    const juce::Graphics::ScopedSaveState saved(g);
    const auto& palette = paletteOf(*this);
    const auto pixels = pixelGridOf(g, *this);
    liftDragged(g, pixels, drag_.dragOffsetX);
    const auto& sign = signDrag->from;
    const auto area = snappedToPixels(pixels, signBounds(sign));
    paintPopupShadow(g, palette, area);
    drawButtonTile(g, palette, area, {.highlighted = true});
    g.setColour(palette.popupOutline);
    strokeInside(g, area, Metrics::kControlRadius, pixels.size(Metrics::kOutlineWidth));
    g.setColour(palette.text);
    drawSign(g, pixels, sign.kind, area, signSizesOf(*this));
}

void ChordRow::drawRuler(juce::Graphics& g) const
{
    const auto& palette = paletteOf(*this);
    const auto ruler = rulerArea();
    const auto numberWidth = layout_.beatWidth * 2;
    const auto insertButton = insertButtonBounds();
    const auto repeatCountArea =
        repeatCount_.isVisible()
            ? std::optional(repeatCount_.getBounds().toFloat().expanded(kRepeatCountBarNumberGap, 0.0f))
            : std::nullopt;
    const auto isCovered = [&insertButton, &repeatCountArea](const juce::Rectangle<float> text)
    {
        return (insertButton && insertButton->intersects(text)) ||
               (repeatCountArea && repeatCountArea->intersects(text));
    };
    for (const auto clip = g.getClipBounds().toFloat();
         const auto& [x, barNumber] :
         linesBetween(drawnLayout(), clip.getX() - kRulerTextInset - numberWidth, clip.getRight()))
    {
        if (!barNumber)
        {
            continue;
        }
        const auto number = juce::String(*barNumber);
        const auto area = ruler.withX(x + kRulerTextInset).withWidth(numberWidth);
        const bool hasError = std::ranges::contains(drawnLayout().barErrors, *barNumber, &BarError::barNumber);
        const auto font = hasError ? smallBoldFont(*this) : smallFont(*this);
        if (endingBracketStartsAt(drawnLayout(), x) ||
            isCovered(area.withWidth(static_cast<float>(textWidth(font, number)))))
        {
            continue;
        }
        g.setColour(hasError ? palette.barError : palette.secondaryText);
        g.setFont(font);
        g.drawText(number, area, juce::Justification::centredLeft, false);
    }
    drawEndingBrackets(g);
    drawBarErrors(g);
}

void ChordRow::drawBarErrors(juce::Graphics& g) const
{
    const auto& palette = paletteOf(*this);
    const auto pixels = pixelGridOf(g, *this);
    const auto lineWidth = pixels.size(kBarErrorLineWidth);
    const auto lineTop = pixels.y(rulerArea().getBottom() - kBarErrorLineGap - kBarErrorLineWidth);
    const auto iconSize = scaledLength(*this, kBarErrorIconSize);
    const auto insertButton = insertButtonBounds();
    for (const auto& error : drawnLayout().barErrors)
    {
        const auto left = pixels.x(error.barSpan.left);
        g.setColour(palette.barError);
        g.fillRect(left, lineTop, pixels.x(error.barSpan.right()) - left, lineWidth);
        const juce::Rectangle icon{error.iconCentre - iconSize / 2, lineTop - kBarErrorLineGap - iconSize, iconSize,
                                   iconSize};
        if (insertButton && insertButton->intersects(icon))
        {
            continue;
        }
        g.fillEllipse(icon);
        g.setColour(palette.onBarError);
        const float errorSymbolSize = iconSize * kErrorSymbolFraction;
        fillIcon(g, exclamationMarkIcon(), icon.withSizeKeepingCentre(errorSymbolSize, errorSymbolSize));
    }
}

void ChordRow::drawEndingBrackets(juce::Graphics& g) const
{
    const auto& brackets = drawnLayout().endingBrackets;
    if (!brackets || !model_.section.repeat)
    {
        return;
    }
    const auto pixels = pixelGridOf(g, *this);
    const auto labels = endingLabels(model_.section.repeat->passCount);
    const auto bracketArea = [this](const RowSpan& bracket)
    {
        return rulerArea()
            .withTrimmedTop(kEndingBracketTopInset)
            .withX(bracket.left)
            .withWidth(bracket.width)
            .reduced(kBlockInset, 0.0f);
    };
    g.setColour(
        paletteOf(*this).text.withMultipliedAlpha(brackets->heldSignRemovesEndings ? kRemovedBracketAlpha : 1.0f));
    g.setFont(smallBoldFont(*this));
    auto first = drawnBracketIn(bracketArea(brackets->first), BracketEnd::Closed);
    if (const auto& insertDrop = hover_.insertDrop; insertDrop && insertDrop->index == brackets->firstEndingStartSlot)
    {
        first = withStartNextToInsertButton(first, insertButtonBoundsAt(insertLine(*insertDrop).centre),
                                            insertDrop->segmentSource);
    }
    drawEndingBracket(g, pixels, first, textOf(labels.first));
    if (brackets->last)
    {
        drawEndingBracket(g, pixels, drawnBracketIn(bracketArea(*brackets->last), BracketEnd::Open),
                          textOf(labels.last));
    }
}

void ChordRow::drawPastEnd(juce::Graphics& g) const
{
    const auto pixels = pixelGridOf(g, *this);
    g.setColour(paletteOf(*this).pastSectionShade);
    g.fillRect(laneArea().withLeft(pixels.x(drawnLayout().sectionEnd)));
}

void ChordRow::drawSectionEnd(juce::Graphics& g) const
{
    if (const auto& layout = drawnLayout();
        !model_.section.slots.empty() && !signReplacesLineAt(layout, layout.sectionEnd))
    {
        g.setColour(paletteOf(*this).text);
        paintVerticalLineCentredOn(g, pixelGridOf(g, *this), laneArea(), layout.sectionEnd, kEndLineWidth);
    }
}

std::optional<juce::Rectangle<float>> ChordRow::drawnBlockBounds(const std::size_t slot) const
{
    const auto* preview = dropPreview();
    if (preview == nullptr)
    {
        return blockBounds(slot);
    }
    const auto erased = erasedByDrop();
    if (std::ranges::binary_search(erased, slot))
    {
        return std::nullopt;
    }
    const auto& dropped = preview->droppedSlots;
    return spanBounds(preview->layout.blocks[indexAfterDrop(slot, erased, dropped.first, dropped.count)]);
}

void ChordRow::drawBlocks(juce::Graphics& g) const
{
    for (std::size_t slot = 0; slot < layout_.blocks.size(); ++slot)
    {
        const auto area = drawnBlockBounds(slot);
        if (!area ||
            !g.clipRegionIntersects(area->expanded(Metrics::kSelectionRingWidth).getSmallestIntegerContainer()))
        {
            continue;
        }
        const bool replaced = slot == replacedSlot();
        const bool faded = (isDragSource(slot) && !drag_.copying) || (replaced && hasChordAt(slot));
        drawBlock(g, slot, *area, blockLook(slot, faded));
        if (replaced)
        {
            drawDropOutline(g, *this, *area);
        }
    }
}

ChordRow::BlockLook ChordRow::blockLook(const std::size_t slot, const bool faded) const
{
    if (editingChord_ && !hasChordAt(slot))
    {
        return BlockLook::Disabled;
    }
    return faded ? BlockLook::Faded : BlockLook::Normal;
}

void ChordRow::drawBlock(juce::Graphics& g, const std::size_t slot, const juce::Rectangle<float> area,
                         const BlockLook look) const
{
    const auto& palette = paletteOf(*this);
    const bool rest = !model_.section.slots[slot].chord;
    auto colours = rest ? restColours(palette) : chordColours(palette, model_.slotTexts[slot].fit);
    if (look == BlockLook::Faded)
    {
        colours = fadedColours(palette, colours);
    }
    if (look == BlockLook::Disabled)
    {
        colours = disabledColours(colours);
    }
    const bool ringed = look == BlockLook::Normal && selection_.contains(slot) && !isDragSource(slot);
    drawBlockFace(g, area, look, colours, blockTexts_[slot], ringed);
}

void ChordRow::drawBlockFace(juce::Graphics& g, const juce::Rectangle<float> area, const BlockLook look,
                             const ChordColours& colours, const BlockText& text, const bool ringed) const
{
    const auto& palette = paletteOf(*this);
    const auto pixels = pixelGridOf(g, *this);
    const auto block = blockShapeOn(pixels, area);
    if (look == BlockLook::Dragged)
    {
        fillDragBorder(g, palette, block.area, block.cornerRadius, pixels.size(Metrics::kDragBorderWidth));
    }
    g.setColour(colours.fill);
    g.fillRoundedRectangle(block.area, block.cornerRadius);
    if (colours.outline && !ringed)
    {
        g.setColour(*colours.outline);
        strokeInside(g, block.area, block.cornerRadius, pixels.size(Metrics::kOutlineWidth));
    }
    const auto sizes = blockSizes(block.area);
    drawBlockText(g, text, block.area, sizes, colours.name, colours.numeral);

    if (ringed)
    {
        drawBlockSelectionRing(g, palette, block, hasRingOutside(sizes.blockWidth, sizes.narrowWidth), pixels);
    }
}

void ChordRow::drawBlockText(juce::Graphics& g, const BlockText& text, const juce::Rectangle<float> area,
                             const BlockSizes& sizes, const juce::Colour nameColour,
                             const juce::Colour numeralColour) const
{
    const auto fit = fitName(sizes, text.widths);
    if (!fit)
    {
        return;
    }
    g.setColour(nameColour);
    g.setFont(blockNameFont(*this, fit->size, text.rest));
    if (fit->rotated)
    {
        drawRotatedName(g, text.name, area, sizes.rotatedLength, fit->truncated);
        return;
    }
    const auto nameArea = blockNameArea(area, sizes.sidePadding);
    g.drawText(text.name, nameArea, juce::Justification::centredLeft, fit->truncated);
    if (fit->numeral)
    {
        const auto numeralTop = nameArea.getBottom() + scaledLength(*this, Metrics::kChordBlockNumeralGap);
        g.setColour(numeralColour);
        text.numeral.paint(
            g, nameArea.withY(numeralTop).withHeight(scaledLength(*this, Metrics::kChordBlockNumeralHeight)),
            juce::Justification::centredLeft);
    }
}

void ChordRow::drawAddBlockButton(juce::Graphics& g) const
{
    if (const auto& layout = drawnLayout(); layout.addBlockButton)
    {
        drawPlusButton(g, *this,
                       {.area = addBlockButtonBounds(layout),
                        .plusLength = scaledLength(*this, kAddBlockButtonPlusSize),
                        .hovered = hover_.hit.kind == RowHitKind::AddBlockButton,
                        .enabled = !editingChord_});
    }
}

bool ChordRow::isMoveRejected() const
{
    if (drag_.kind != DragKind::Move || !drag_.drop)
    {
        return false;
    }
    return isDropRejected(model_.section, drag_.dragged, *drag_.drop, drag_.copying, model_.songMeter);
}

bool ChordRow::isIncomingDropRejected(const std::size_t index) const
{
    switch (hover_.incomingDrag)
    {
    case IncomingDrag::None:
        return false;
    case IncomingDrag::Chord:
        return !progression::canInsertBar(model_.section, index, model_.songMeter);
    case IncomingDrag::MidiFile:
        return progression::isFull(model_.section, model_.songMeter);
    }
    std::unreachable();
}

std::optional<juce::Rectangle<float>> ChordRow::insertButtonBounds() const
{
    if (const auto& insertDrop = hover_.insertDrop)
    {
        return insertButtonBoundsAt(insertLine(*insertDrop).centre);
    }
    if (drag_.rejected)
    {
        return insertButtonBoundsAt(insertLine(*drag_.insertUnderPointer).centre);
    }
    if (incoming_.drop && !incoming_.preview)
    {
        return insertButtonBoundsAt(insertLine(*incoming_.drop).centre);
    }
    return std::nullopt;
}

void ChordRow::drawInsertButton(juce::Graphics& g) const
{
    const auto& insertDrop = hover_.insertDrop;
    if (!insertDrop)
    {
        return;
    }
    const auto x = insertLine(*insertDrop).centre;
    if (isIncomingDropRejected(insertDrop->index))
    {
        drawRejectedInsert(g, x);
        return;
    }
    const auto& palette = paletteOf(*this);
    const auto pixels = pixelGridOf(g, *this);
    const auto button = fillInsertButton(g, x);
    const auto scale = insertButtonScale();
    const bool hovered = hover_.hit.kind == RowHitKind::Gap;
    g.setColour(hovered ? palette.text : palette.secondaryText);
    drawInsertLine(g, x, button.getBottom(), hovered ? kBarLineWidth : Metrics::kOutlineWidth);
    drawPlusButton(g, *this,
                   {.area = button,
                    .cornerRadius = insertButtonRadius(pixels),
                    .outline = Outline::Solid,
                    .plusLineScale = scale,
                    .plusLength = std::round(kInsertButtonPlusSize * scale),
                    .hovered = hovered});
}

juce::Rectangle<float> ChordRow::fillInsertButton(juce::Graphics& g, const float x) const
{
    const auto pixels = pixelGridOf(g, *this);
    const auto button = snappedToPixels(pixels, insertButtonBoundsAt(x));
    g.setColour(paletteOf(*this).background);
    g.fillRoundedRectangle(button, insertButtonRadius(pixels));
    return button;
}

float ChordRow::insertButtonRadius(const PixelGrid& pixels) const
{
    return pixels.size(Metrics::kControlRadius * insertButtonScale());
}

void ChordRow::drawRejectedInsert(juce::Graphics& g, const float x) const
{
    const auto button = fillInsertButton(g, x);
    g.setColour(paletteOf(*this).errorRed);
    drawInsertLine(g, x, button.getBottom(), kBarLineWidth);
    fillIcon(g, notAllowedIcon(), button);
}

void ChordRow::drawInsertLine(const juce::Graphics& g, const float x, const float top, const float width) const
{
    const auto pixels = pixelGridOf(g, *this);
    const auto bottom = pixels.y(laneArea().getBottom() - kBlockInset);
    const auto lineWidth = pixels.size(width);
    const auto left = pixels.x(x - lineWidth / 2);
    g.fillRect(juce::Rectangle(left, top, lineWidth, bottom - top));
}

} // namespace guitarcomposer::plugin
