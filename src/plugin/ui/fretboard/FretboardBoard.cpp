// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/fretboard/FretboardBoard.h"

#include "engine/theory/pitch/Arithmetic.h"
#include "plugin/guitar/FretboardNotes.h"
#include "plugin/ui/Depth.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/fretboard/EditCursors.h"

#include <algorithm>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

const Hint kBoardHint{.label = "Fretboard", .text = "Click a note to hear it."};
constexpr std::int32_t kCursorSize = 24;
constexpr float kPearlWhiteMix = 0.6f;
constexpr float kPearlShineCentre = 0.35f;
constexpr float kPearlShineReach = 0.7f;

struct NoteLook
{
    std::optional<juce::Colour> fill;
    std::optional<juce::Colour> outline{};
    juce::Colour text;
    bool bold = false;
    bool underlined = false;
    bool raised = false;
};

NoteLook roleLook(const NoteRole role, const Palette& palette, const FretboardColours& colours)
{
    switch (role)
    {
    case NoteRole::Plain:
        return {.fill = std::nullopt, .text = palette.parchment};
    case NoteRole::Outside:
        return {.fill = std::nullopt, .text = palette.outsideNote};
    case NoteRole::InScale:
        return {.fill = std::nullopt, .text = colours.scaleNote};
    case NoteRole::Root:
        return {.fill = std::nullopt, .text = colours.rootNote, .bold = true, .underlined = true};
    }
    std::unreachable();
}

NoteLook lookOf(const CellFill fill, const NoteRole role, const Palette& palette, const FretboardColours& colours)
{
    const auto byRole = roleLook(role, palette, colours);
    switch (fill)
    {
    case CellFill::Played:
        if (role == NoteRole::Outside)
        {
            return {
                .fill = palette.outsidePlayedFill, .text = palette.onOutsidePlayedFill, .bold = true, .raised = true};
        }
        return {.fill = colours.playedFill,
                .text = colours.onPlayedFill,
                .bold = true,
                .underlined = byRole.underlined,
                .raised = true};
    case CellFill::Hovered:
        if (role == NoteRole::Outside)
        {
            return {.fill = palette.outsideHoverCell, .outline = palette.parchment, .text = palette.bone};
        }
        return {.fill = colours.hoverCell,
                .outline = colours.hoverOutline,
                .text = palette.bone,
                .bold = byRole.bold,
                .underlined = byRole.underlined};
    case CellFill::ChordPitch:
        if (role == NoteRole::Outside)
        {
            return {.fill = palette.outsideChordFill,
                    .outline = palette.outsideChordOutline,
                    .text = palette.onOutsideChordFill};
        }
        return {.fill = colours.chordFill,
                .outline = colours.chordOutline,
                .text = byRole.text,
                .bold = byRole.bold,
                .underlined = byRole.underlined};
    case CellFill::None:
        break;
    }
    return byRole;
}

void paintNoteFill(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> area, const NoteLook& look,
                   const float lineWidth)
{
    if (look.raised)
    {
        paintFingertip(g, palette, area, *look.fill);
        return;
    }
    g.setColour(*look.fill);
    g.fillRoundedRectangle(area, Metrics::kCellFillRadius);
    if (look.outline)
    {
        g.setColour(*look.outline);
        g.drawRoundedRectangle(area.reduced(lineWidth / 2.0f), Metrics::kCellFillRadius - lineWidth / 2.0f, lineWidth);
    }
}

void paintPearl(juce::Graphics& g, const juce::Rectangle<float> area, const juce::Colour inlay)
{
    const auto shineCentre = area.getRelativePoint(kPearlShineCentre, kPearlShineCentre);
    const auto shineEnd = shineCentre.translated(area.getWidth() * kPearlShineReach, 0.0f);
    const auto shine = inlay.interpolatedWith(juce::Colours::white, kPearlWhiteMix);
    g.setGradientFill(juce::ColourGradient(shine, shineCentre, inlay, shineEnd, true));
    g.fillEllipse(area);
}

bool differsOnlyInPaint(FretboardModel changed, const FretboardModel& current)
{
    changed.colour = current.colour;
    changed.selected = current.selected;
    return changed == current;
}

XRange columnSpan(const FretColumn& column, const PixelGrid& pixels)
{
    return {.left = pixels.x(column.left), .right = pixels.x(column.left + column.width)};
}

float wireWidth(const FretColumn& column, const PixelGrid& pixels)
{
    return pixels.size(column.isNut ? Metrics::kNutWidth : Metrics::kFretWireWidth);
}

bool holdsCapoBar(const FretColumn& column)
{
    return column.holdsCapo && !column.isNut;
}

} // namespace

FretboardBoard::FretboardBoard()
{
    setHint(*this, kBoardHint);
    relayout();
}

void FretboardBoard::setModel(FretboardModel model)
{
    if (model == model_)
    {
        return;
    }
    const bool layoutChanged = !differsOnlyInPaint(model, model_);
    model_ = std::move(model);
    hovered_.reset();
    showHint(std::nullopt);
    if (layoutChanged)
    {
        relayout();
    }
    else
    {
        repaint();
    }
    rehover();
}

void FretboardBoard::rehover()
{
    if (isMouseOver())
    {
        setHovered(cellAt(getMouseXYRelative().toFloat()));
    }
    updateCursor(juce::ModifierKeys::currentModifiers);
}

void FretboardBoard::setAvailableWidth(const std::int32_t width)
{
    if (width == availableWidth_)
    {
        return;
    }
    availableWidth_ = width;
    relayout();
}

void FretboardBoard::lookAndFeelChanged()
{
    relayout();
}

void FretboardBoard::relayout()
{
    const auto nutWidth = static_cast<float>(widthForFont(*this, Metrics::kNutColumnWidth));
    const auto minFretWidth =
        static_cast<float>(widthForFont(*this, Metrics::kNoteCellWidth) + Metrics::kFretMinPadding);
    noteNames_ = NoteNameGlyphs::build(*this, model_.scale, model_.display, FontWeight::Medium);
    boldNoteNames_ = NoteNameGlyphs::build(*this, model_.scale, model_.display, FontWeight::Bold);
    layout_ = layoutFretboard(model_.neck, static_cast<float>(availableWidth_), nutWidth, minFretWidth);
    setSize(juce::roundToInt(layout_.width), preferredHeight());
    repaint();
}

std::int32_t FretboardBoard::rowHeight() const
{
    return widthForFont(*this, Metrics::kFretRowHeight);
}

std::int32_t FretboardBoard::boardHeight() const
{
    return rowHeight() * model_.tuning.stringCount();
}

std::int32_t FretboardBoard::preferredHeight() const
{
    return boardHeight() + widthForFont(*this, Metrics::kInlayRowHeight) +
           widthForFont(*this, Metrics::kFretNumberHeight);
}

std::optional<XRange> FretboardBoard::shapeArea(const guitar::Shape& shape) const
{
    return shapeRange(layout_, shape, model_.neck.capo);
}

std::int32_t FretboardBoard::rowOf(const std::int32_t string) const
{
    return model_.tuning.stringCount() - 1 - string;
}

std::optional<FretboardBoard::Cell> FretboardBoard::cellAt(const juce::Point<float> position) const
{
    if (position.y < 0.0f || position.y >= static_cast<float>(boardHeight()))
    {
        return std::nullopt;
    }
    const auto fret = fretAt(layout_, position.x);
    if (!fret)
    {
        return std::nullopt;
    }
    const auto row = static_cast<std::int32_t>(position.y) / rowHeight();
    return Cell{.string = rowOf(row), .fret = *fret};
}

std::int32_t FretboardBoard::midiAt(const Cell& cell) const
{
    return model_.tuning.openMidi(cell.string) + cell.fret;
}

std::optional<std::int32_t> FretboardBoard::hoveredMidi() const
{
    return hovered_ ? std::optional(midiAt(*hovered_)) : std::nullopt;
}

void FretboardBoard::showHint(const std::optional<Cell>& cell)
{
    if (!cell)
    {
        setHint(*this, kBoardHint);
        return;
    }
    auto text = noteHint(model_.tuning, cell->string, boardFret(model_.neck, cell->fret), midiAt(*cell), model_.scale,
                         model_.display);
    if (model_.selected)
    {
        text = editHint(*model_.selected, clickAt(*cell), text, kCommandClick, model_.tuning, model_.scale,
                        model_.display);
    }
    setHint(*this, {.label = "Note", .text = textOf(text)});
}

juce::Rectangle<float> FretboardBoard::cellArea(const FretColumn& column, const std::int32_t string) const
{
    return {column.left, static_cast<float>(rowOf(string) * rowHeight()), column.width,
            static_cast<float>(rowHeight())};
}

void FretboardBoard::setHovered(const std::optional<Cell>& cell)
{
    if (cell == hovered_)
    {
        return;
    }
    const auto before = hoveredMidi();
    hovered_ = cell;
    if (const auto after = hoveredMidi(); after != before)
    {
        repaintCellsOf(before);
        repaintCellsOf(after);
    }
    showHint(cell);
}

void FretboardBoard::repaintCellsOf(const std::optional<std::int32_t> midi)
{
    if (!midi)
    {
        return;
    }
    for (const auto& column : layout_.columns)
    {
        for (std::int32_t string = 0; string < model_.tuning.stringCount(); ++string)
        {
            if (midiAt({.string = string, .fret = column.fret}) == *midi)
            {
                repaint(cellArea(column, string).getSmallestIntegerContainer());
            }
        }
    }
}

std::int32_t FretboardBoard::fretFromCapo(const Cell& cell) const
{
    return cell.fret - model_.neck.capo;
}

FretEdit FretboardBoard::editAt(const Cell& cell) const
{
    return fretEditAt(model_.selected, cell.string, fretFromCapo(cell));
}

FretClick FretboardBoard::clickAt(const Cell& cell) const
{
    return {.string = cell.string, .fret = fretFromCapo(cell), .midi = midiAt(cell)};
}

void FretboardBoard::updateCursor(const juce::ModifierKeys& modifiers)
{
    const auto edit = hovered_ && modifiers.isCommandDown() ? editAt(*hovered_) : FretEdit::None;
    if (edit == FretEdit::None)
    {
        setMouseCursor(juce::MouseCursor::NormalCursor);
        return;
    }
    setMouseCursor(editCursor(edit));
}

const juce::MouseCursor& FretboardBoard::editCursor(const FretEdit edit)
{
    const auto key = std::pair(edit, widthForFont(*this, kCursorSize));
    if (const auto found = editCursors_.find(key); found != editCursors_.end())
    {
        return found->second;
    }
    return editCursors_.emplace(key, drawEditCursor(edit, key.second)).first->second;
}

void FretboardBoard::mouseMove(const juce::MouseEvent& event)
{
    setHovered(cellAt(event.position));
    updateCursor(event.mods);
}

void FretboardBoard::modifierKeysChanged(const juce::ModifierKeys& modifiers)
{
    updateCursor(modifiers);
    Component::modifierKeysChanged(modifiers);
}

void FretboardBoard::mouseExit(const juce::MouseEvent& event)
{
    setHovered(std::nullopt);
    updateCursor(event.mods);
}

void FretboardBoard::mouseDown(const juce::MouseEvent& event)
{
    const auto cell = cellAt(event.position);
    if (!cell)
    {
        return;
    }
    if (event.mods.isCommandDown() && editAt(*cell) != FretEdit::None)
    {
        if (onEdit)
        {
            onEdit(clickAt(*cell));
        }
        return;
    }
    if (onClick)
    {
        onClick(clickAt(*cell));
    }
}

void FretboardBoard::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    const auto pixels = pixelGridOf(g, *this);
    const auto neck = neckArea(pixels);
    paintSunkenNeck(g, palette, neck);
    paintBlockedFrets(g, pixels);
    paintRowLines(g, pixels);
    paintWires(g, pixels);
    paintNeckShadow(g, palette, neck);
    paintNotes(g, pixels);
    paintCapoBar(g, pixels);
    paintInlays(g, pixels);
    paintFretNumbers(g);
}

juce::Rectangle<float> FretboardBoard::neckArea(const PixelGrid& pixels) const
{
    return juce::Rectangle<float>::leftTopRightBottom(pixels.x(0.0f), pixels.y(0.0f), pixels.x(layout_.width),
                                                      pixels.y(static_cast<float>(boardHeight())));
}

juce::Rectangle<float> FretboardBoard::columnArea(const FretColumn& column, const PixelGrid& pixels) const
{
    const auto span = columnSpan(column, pixels);
    return neckArea(pixels).withLeft(span.left).withRight(span.right);
}

juce::Rectangle<float> FretboardBoard::wireArea(const FretColumn& column, const PixelGrid& pixels) const
{
    const auto wire = wireSpan(columnSpan(column, pixels), wireWidth(column, pixels), model_.neck.leftHanded);
    return neckArea(pixels).withLeft(wire.left).withRight(wire.right);
}

XRange FretboardBoard::capoBar(const FretColumn& column, const PixelGrid& pixels) const
{
    return capoBarSpan(columnSpan(column, pixels), wireWidth(column, pixels), pixels.size(Metrics::kCapoBarWidth),
                       pixels.size(Metrics::kCapoBarGap), model_.neck.leftHanded);
}

float FretboardBoard::rowLineTop(const std::int32_t row) const
{
    return static_cast<float>((row + 1) * rowHeight()) - Metrics::kOutlineWidth;
}

void FretboardBoard::paintBlockedFrets(juce::Graphics& g, const PixelGrid& pixels) const
{
    g.setColour(paletteOf(*this).blockedFret);
    for (const auto& column : layout_.columns)
    {
        if (!column.playable)
        {
            g.fillRect(columnArea(column, pixels));
        }
    }
}

void FretboardBoard::paintRowLines(juce::Graphics& g, const PixelGrid& pixels) const
{
    const auto neck = neckArea(pixels);
    const auto thickness = pixels.size(Metrics::kOutlineWidth);
    g.setColour(paletteOf(*this).outline);
    for (std::int32_t row = 0; row < model_.tuning.stringCount(); ++row)
    {
        g.fillRect(neck.withTop(pixels.y(rowLineTop(row))).withHeight(thickness));
    }
}

void FretboardBoard::paintWires(juce::Graphics& g, const PixelGrid& pixels) const
{
    const auto& palette = paletteOf(*this);
    const auto highlightWidth = pixels.size(Metrics::kOutlineWidth);
    for (const auto& column : layout_.columns)
    {
        const auto wire = wireArea(column, pixels);
        if (!column.isNut)
        {
            const auto highlightX = model_.neck.leftHanded ? wire.getRight() : wire.getX() - highlightWidth;
            g.setColour(palette.bevelLight);
            g.fillRect(wire.withX(highlightX).withWidth(highlightWidth));
        }
        g.setColour(column.isNut ? palette.boneNut : palette.fretWire);
        g.fillRect(wire);
    }
}

void FretboardBoard::paintNotes(juce::Graphics& g, const PixelGrid& pixels) const
{
    const auto& palette = paletteOf(*this);
    const auto& colours = fretboardColours(palette, model_.colour);
    for (const auto& column : layout_.columns)
    {
        for (std::int32_t string = 0; string < model_.tuning.stringCount(); ++string)
        {
            paintNote(g, column, string, pixels, palette, colours);
        }
    }
}

juce::Rectangle<float> FretboardBoard::fillArea(const FretColumn& column, const std::int32_t string,
                                                const PixelGrid& pixels) const
{
    const auto row = rowOf(string);
    const auto inset = pixels.size(static_cast<float>(widthForFont(*this, Metrics::kNoteCellInset)));
    const auto gap = pixels.size(Metrics::kNoteFillGap);
    const auto span =
        holdsCapoBar(column)
            ? fillSpanBesideCapo(columnSpan(column, pixels), capoBar(column, pixels), gap, model_.neck.leftHanded)
            : fillSpan(columnSpan(column, pixels), wireWidth(column, pixels), gap, model_.neck.leftHanded);
    return juce::Rectangle<float>::leftTopRightBottom(span.left,
                                                      pixels.y(static_cast<float>(row * rowHeight())) + inset,
                                                      span.right, pixels.y(rowLineTop(row)) - inset);
}

void FretboardBoard::paintNote(juce::Graphics& g, const FretColumn& column, const std::int32_t string,
                               const PixelGrid& pixels, const Palette& palette, const FretboardColours& colours) const
{
    if (!g.clipRegionIntersects(cellArea(column, string).getSmallestIntegerContainer()))
    {
        return;
    }
    const auto area = fillArea(column, string, pixels);
    const Cell cell{.string = string, .fret = column.fret};
    const auto midi = midiAt(cell);
    const auto pitchClass = theory::pitchClassOf(midi);
    const auto fill =
        column.playable ? cellFill(model_.selected, string, fretFromCapo(cell), midi, hoveredMidi()) : CellFill::None;
    const auto look = lookOf(fill, noteRole(pitchClass, model_.scale), palette, colours);
    const float alpha = column.playable ? 1.0f : Metrics::kBlockedNoteAlpha;
    if (look.fill)
    {
        paintNoteFill(g, palette, area, look, pixels.size(Metrics::kOutlineWidth));
    }
    g.setColour(look.text.withMultipliedAlpha(alpha));
    (look.bold ? boldNoteNames_ : noteNames_).draw(g, pitchClass, area, octaveMark(midi, model_.scale));
    if (look.underlined)
    {
        g.fillRect(underlineArea(area, pixels));
    }
}

juce::Rectangle<float> FretboardBoard::underlineArea(const juce::Rectangle<float> noteArea,
                                                     const PixelGrid& pixels) const
{
    const auto width = static_cast<float>(widthForFont(*this, Metrics::kRootUnderlineWidth));
    const auto gap = static_cast<float>(widthForFont(*this, Metrics::kRootUnderlineGap));
    const auto thickness = pixels.size(Metrics::kOutlineWidth);
    const auto left = pixels.x(noteArea.getCentreX() - width / 2.0f);
    const auto bottom = noteArea.getBottom() - pixels.size(gap);
    return juce::Rectangle<float>::leftTopRightBottom(left, bottom - thickness, left + pixels.size(width), bottom);
}

void FretboardBoard::paintCapoBar(juce::Graphics& g, const PixelGrid& pixels) const
{
    const auto column = std::ranges::find_if(layout_.columns, holdsCapoBar);
    if (column == layout_.columns.end())
    {
        return;
    }
    const auto neck = neckArea(pixels);
    const auto bar = capoBar(*column, pixels);
    const auto& palette = paletteOf(*this);
    // Without the clip the bar's shadow spills over the neck's lower edge.
    const juce::Graphics::ScopedSaveState state(g);
    juce::Path clip;
    clip.addRectangle(neck);
    g.reduceClipRegion(clip);
    paintFingertip(g, palette, neck.withLeft(bar.left).withRight(bar.right), palette.capoBar);
}

void FretboardBoard::paintInlays(juce::Graphics& g, const PixelGrid& pixels) const
{
    const auto rowTop = static_cast<float>(boardHeight());
    const auto rowHeightPx = static_cast<float>(widthForFont(*this, Metrics::kInlayRowHeight));
    const auto centreY = rowTop + rowHeightPx / 2.0f;
    const auto size = pixels.size(Metrics::kInlayDotSize);
    const auto& inlay = paletteOf(*this).inlay;
    for (const auto& column : layout_.columns)
    {
        const auto span = columnSpan(column, pixels);
        const auto centreX = (span.left + span.right) / 2.0f;
        const auto middleDot = static_cast<float>(column.inlayDots - 1) / 2.0f;
        for (std::int32_t dot = 0; dot < column.inlayDots; ++dot)
        {
            const float x =
                centreX + (static_cast<float>(dot) - middleDot) * (Metrics::kInlayDotSize + Metrics::kInlayDotGap);
            const juce::Rectangle pearl(pixels.x(x - size / 2.0f), pixels.y(centreY - size / 2.0f), size, size);
            paintPearl(g, pearl, inlay);
        }
    }
}

void FretboardBoard::paintFretNumbers(juce::Graphics& g) const
{
    const auto top = static_cast<float>(boardHeight() + widthForFont(*this, Metrics::kInlayRowHeight));
    const auto height = static_cast<float>(widthForFont(*this, Metrics::kFretNumberHeight));
    const auto& palette = paletteOf(*this);
    const auto font = smallFont(*this);
    g.setFont(font);
    for (const auto& column : layout_.columns)
    {
        g.setColour(column.holdsCapo ? palette.bone : palette.inlay);
        const auto text = juce::String(column.label);
        if (column.isNut)
        {
            const auto edge =
                model_.neck.leftHanded ? juce::Justification::centredRight : juce::Justification::centredLeft;
            g.drawText(text, juce::Rectangle(0.0f, top, layout_.width, height), edge, false);
            continue;
        }
        const auto width = std::max(column.width, static_cast<float>(textWidth(font, text)));
        const auto area = juce::Rectangle(column.left, top, column.width, height)
                              .withSizeKeepingCentre(width, height)
                              .constrainedWithin(getLocalBounds().toFloat());
        g.drawText(text, area, juce::Justification::centred, false);
    }
}

} // namespace guitarcomposer::plugin
