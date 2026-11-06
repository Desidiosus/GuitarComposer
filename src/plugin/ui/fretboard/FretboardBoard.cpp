// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/fretboard/FretboardBoard.h"

#include "engine/theory/Arithmetic.h"
#include "engine/theory/Constants.h"
#include "plugin/FretboardNotes.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

const Hint kBoardHint{.label = "Fretboard", .text = "Click a note to hear it."};

struct NoteLook
{
    std::optional<juce::Colour> chip;
    juce::Colour text;
};

NoteLook lookOf(const NoteRole role, const Palette& palette)
{
    switch (role)
    {
    case NoteRole::Plain:
        return {.chip = std::nullopt, .text = palette.dimText};
    case NoteRole::Outside:
        return {.chip = std::nullopt, .text = palette.outsideNote};
    case NoteRole::InScale:
        return {.chip = palette.scaleNote, .text = palette.onScaleNote};
    case NoteRole::Root:
        return {.chip = palette.scaleRoot, .text = palette.onScaleRoot};
    case NoteRole::Chord:
        return {.chip = palette.accent, .text = palette.onChordNote};
    }
    return {.chip = std::nullopt, .text = palette.text};
}

std::optional<juce::Colour> chipColour(const NoteLook& look, const bool hovered, const Palette& palette)
{
    if (!hovered)
    {
        return look.chip;
    }
    return look.chip ? look.chip->brighter(Metrics::kHoverChipBrightness) : palette.hoverCell;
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
    model_ = std::move(model);
    hovered_.reset();
    relayout();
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
    noteChipWidth_ = static_cast<float>(widthForFont(*this, Metrics::kNoteChipWidth));
    const auto minFretWidth = noteChipWidth_ + static_cast<float>(Metrics::kFretMinPadding);
    noteNames_ = buildNoteNames();
    layout_ = layoutFretboard(model_.neck, static_cast<float>(availableWidth_), nutWidth, minFretWidth);
    setSize(static_cast<std::int32_t>(std::ceil(layout_.width)), preferredHeight());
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
    const auto numberHeight = juce::roundToInt(smallFont(*this).getHeight()) + Metrics::kFretMinPadding;
    return boardHeight() + widthForFont(*this, Metrics::kInlayRowHeight) + numberHeight;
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

bool FretboardBoard::isChordNote(const Cell& cell) const
{
    const auto& chord = model_.chord;
    return cell.string < chord.stringCount() && chord.sounds(cell.string) &&
           chord.frets[static_cast<std::size_t>(cell.string)] == cell.fret - model_.neck.capo;
}

void FretboardBoard::showHint(const std::optional<Cell>& cell)
{
    if (!cell)
    {
        setHint(*this, kBoardHint);
        return;
    }
    const auto text = noteHint(model_.tuning, cell->string, boardFret(model_.neck, cell->fret), midiAt(*cell),
                               model_.scale, model_.display);
    setHint(*this, {.label = "Note", .text = juce::String::fromUTF8(text.c_str())});
}

juce::Rectangle<std::int32_t> FretboardBoard::cellBounds(const Cell& cell) const
{
    const auto column = std::ranges::find(layout_.columns, cell.fret, &FretColumn::fret);
    if (column == layout_.columns.end())
    {
        return {};
    }
    return juce::Rectangle(column->left, static_cast<float>(rowOf(cell.string) * rowHeight()), column->width,
                           static_cast<float>(rowHeight()))
        .getSmallestIntegerContainer();
}

void FretboardBoard::setHovered(const std::optional<Cell>& cell)
{
    if (cell == hovered_)
    {
        return;
    }
    for (const auto& changed : {hovered_, cell})
    {
        if (changed)
        {
            repaint(cellBounds(*changed));
        }
    }
    hovered_ = cell;
    showHint(cell);
}

void FretboardBoard::mouseMove(const juce::MouseEvent& event)
{
    setHovered(cellAt(event.position));
}

void FretboardBoard::mouseExit(const juce::MouseEvent&)
{
    setHovered(std::nullopt);
}

void FretboardBoard::mouseDown(const juce::MouseEvent& event)
{
    if (const auto cell = cellAt(event.position); cell && onClick)
    {
        onClick({.string = cell->string, .fret = cell->fret - model_.neck.capo, .midi = midiAt(*cell)});
    }
}

void FretboardBoard::paint(juce::Graphics& g)
{
    paintColumns(g);
    paintRowLines(g);
    paintNotes(g);
    paintCapoBar(g);
    paintInlays(g);
    paintFretNumbers(g);
}

void FretboardBoard::paintColumns(juce::Graphics& g) const
{
    const auto& palette = paletteOf(*this);
    const auto height = static_cast<float>(boardHeight());
    const bool wireOnRight = !model_.neck.leftHanded;
    for (const auto& column : layout_.columns)
    {
        const juce::Rectangle area(column.left, 0.0f, column.width, height);
        if (!column.playable)
        {
            g.setColour(palette.blockedFret);
            g.fillRect(area);
        }
        const float wireWidth = column.isNut ? Metrics::kNutWidth : Metrics::kFretWireWidth;
        const float wireX = wireOnRight ? area.getRight() - wireWidth : area.getX();
        g.setColour(column.isNut ? palette.nut : palette.fretWire);
        g.fillRect(juce::Rectangle(wireX, 0.0f, wireWidth, height));
    }
}

void FretboardBoard::paintRowLines(juce::Graphics& g) const
{
    g.setColour(paletteOf(*this).outline);
    for (std::int32_t row = 1; row <= model_.tuning.stringCount(); ++row)
    {
        g.drawHorizontalLine(row * rowHeight() - 1, 0.0f, layout_.width);
    }
}

FretboardBoard::NoteNames FretboardBoard::buildNoteNames() const
{
    NoteNames names{.letterFont = fontOfHeight(*this, Metrics::kNoteFontHeight),
                    .accidentalFont = fontOfHeight(*this, Metrics::kNoteFontHeight * Metrics::kAccidentalScale),
                    .byPitchClass = {}};
    for (std::int32_t pitchClass = 0; pitchClass < theory::kSemitonesPerOctave; ++pitchClass)
    {
        const auto label = noteLabel(pitchClass, model_.scale, model_.display);
        // ReSharper disable once CppUseStructuredBinding
        auto& name = names.byPitchClass[static_cast<std::size_t>(pitchClass)];
        name.letter = juce::String::fromUTF8(label.data(), 1);
        name.accidental = juce::String::fromUTF8(label.data() + 1, static_cast<std::int32_t>(label.size()) - 1);
        name.letterWidth = static_cast<float>(textWidth(names.letterFont, name.letter));
        name.accidentalWidth =
            name.accidental.isEmpty() ? 0.0f : static_cast<float>(textWidth(names.accidentalFont, name.accidental));
    }
    return names;
}

void FretboardBoard::paintNotes(juce::Graphics& g) const
{
    const auto& palette = paletteOf(*this);
    for (const auto& column : layout_.columns)
    {
        for (std::int32_t string = 0; string < model_.tuning.stringCount(); ++string)
        {
            paintNote(g, column, string, palette);
        }
    }
}

void FretboardBoard::paintNote(juce::Graphics& g, const FretColumn& column, const std::int32_t string,
                               const Palette& palette) const
{
    const juce::Rectangle area(column.left, static_cast<float>(rowOf(string) * rowHeight()), column.width,
                               static_cast<float>(rowHeight()));
    if (!g.clipRegionIntersects(area.getSmallestIntegerContainer()))
    {
        return;
    }
    const Cell cell{.string = string, .fret = column.fret};
    const auto pitchClass = theory::positiveModulo(midiAt(cell), theory::kSemitonesPerOctave);
    const bool inChord = isChordNote(cell);
    const auto look = lookOf(noteRole(pitchClass, model_.scale, inChord), palette);
    const float alpha = column.playable ? 1.0f : Metrics::kBlockedNoteAlpha;
    const auto chipWidth = std::min(noteChipWidth_, column.width - static_cast<float>(Metrics::kFretMinPadding));
    const auto chip = area.withSizeKeepingCentre(chipWidth, area.getHeight() - 2.0f * Metrics::kNoteChipInset);
    if (const auto fill = chipColour(look, hovered_ == cell, palette))
    {
        g.setColour(fill->withMultipliedAlpha(alpha));
        g.fillRoundedRectangle(chip, chip.getHeight() / 2.0f);
    }
    if (inChord)
    {
        g.setColour(palette.chordRing.withMultipliedAlpha(alpha));
        g.drawRoundedRectangle(chip, chip.getHeight() / 2.0f, Metrics::kChordRingWidth);
    }
    g.setColour(look.text.withMultipliedAlpha(alpha));
    // ReSharper disable once CppUseStructuredBinding
    const auto& name = noteNames_.byPitchClass[static_cast<std::size_t>(pitchClass)];
    auto text = area.withSizeKeepingCentre(name.letterWidth + name.accidentalWidth, area.getHeight());
    g.setFont(noteNames_.letterFont);
    g.drawText(name.letter, text.removeFromLeft(name.letterWidth), juce::Justification::centred, false);
    g.setFont(noteNames_.accidentalFont);
    g.drawText(name.accidental, text, juce::Justification::centred, false);
}

void FretboardBoard::paintCapoBar(juce::Graphics& g) const
{
    if (!layout_.capoBarX)
    {
        return;
    }
    const auto width = static_cast<float>(widthForFont(*this, Metrics::kCapoBarWidth));
    const juce::Rectangle bar(*layout_.capoBarX - width / 2.0f, 0.0f, width, static_cast<float>(boardHeight()));
    g.setColour(paletteOf(*this).capoBar);
    g.fillRoundedRectangle(bar, width / 2.0f);
}

void FretboardBoard::paintInlays(juce::Graphics& g) const
{
    const auto rowTop = static_cast<float>(boardHeight());
    const auto rowHeightPx = static_cast<float>(widthForFont(*this, Metrics::kInlayRowHeight));
    const auto centreY = rowTop + rowHeightPx / 2.0f;
    g.setColour(paletteOf(*this).inlay);
    for (const auto& column : layout_.columns)
    {
        const auto centreX = column.left + column.width / 2.0f;
        const auto middleDot = static_cast<float>(column.inlayDots - 1) / 2.0f;
        for (std::int32_t dot = 0; dot < column.inlayDots; ++dot)
        {
            const float x =
                centreX + (static_cast<float>(dot) - middleDot) * (Metrics::kInlayDotSize + Metrics::kInlayDotGap);
            g.fillEllipse(juce::Rectangle(Metrics::kInlayDotSize, Metrics::kInlayDotSize).withCentre({x, centreY}));
        }
    }
}

void FretboardBoard::paintFretNumbers(juce::Graphics& g) const
{
    const auto top = static_cast<float>(boardHeight() + widthForFont(*this, Metrics::kInlayRowHeight));
    const auto height = static_cast<float>(getHeight()) - top;
    const auto& palette = paletteOf(*this);
    const auto font = smallFont(*this);
    g.setFont(font);
    for (const auto& column : layout_.columns)
    {
        const bool capoLabel = column.isNut && !column.label.empty();
        g.setColour(capoLabel ? palette.accent : palette.inlay);
        const auto text = juce::String(column.label);
        const auto width = std::max(column.width, static_cast<float>(textWidth(font, text)));
        const auto area = juce::Rectangle(column.left, top, column.width, height)
                              .withSizeKeepingCentre(width, height)
                              .constrainedWithin(getLocalBounds().toFloat());
        g.drawText(text, area, juce::Justification::centred, false);
    }
}

} // namespace guitarcomposer::plugin
