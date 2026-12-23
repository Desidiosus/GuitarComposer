// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Tuning.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/scales/Scale.h"
#include "plugin/guitar/FretboardLayout.h"
#include "plugin/guitar/FretboardNotes.h"
#include "plugin/state/InstrumentState.h"
#include "plugin/ui/fretboard/NoteNameGlyphs.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>
#include <optional>
#include <utility>

namespace guitarcomposer::plugin
{

struct Palette;
struct FretboardColours;
struct PixelGrid;

struct FretboardModel
{
    guitar::Tuning tuning = guitar::standardTuning();
    NeckSetup neck;
    std::int32_t highestCapo = kHighestCapo;
    std::optional<theory::Scale> scale;
    theory::DisplayOptions display;
    FretboardColour colour = FretboardColour::Gold;
    std::optional<SelectedChord> selected;

    bool operator==(const FretboardModel&) const = default;
};

class FretboardBoard final : public juce::Component
{
  public:
    FretboardBoard();

    void setModel(FretboardModel model);
    void setAvailableWidth(std::int32_t width);
    [[nodiscard]] std::int32_t preferredHeight() const;
    [[nodiscard]] std::optional<XRange> rangeOf(const guitar::Shape& shape) const;

    std::function<void(const FretClick&)> onClick;
    std::function<void(const FretClick&)> onEdit;

    void paint(juce::Graphics& g) override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void modifierKeysChanged(const juce::ModifierKeys& modifiers) override;
    void lookAndFeelChanged() override;

  private:
    struct Cell
    {
        std::int32_t string = 0;
        std::int32_t fret = 0;

        bool operator==(const Cell&) const = default;
    };

    void relayout();
    [[nodiscard]] std::int32_t rowHeight() const;
    [[nodiscard]] std::int32_t boardHeight() const;
    [[nodiscard]] std::int32_t rowOfString(std::int32_t string) const;
    [[nodiscard]] std::int32_t stringOfRow(std::int32_t row) const;
    [[nodiscard]] std::optional<Cell> cellAt(juce::Point<float> position) const;
    [[nodiscard]] std::int32_t midiAt(const Cell& cell) const;
    [[nodiscard]] std::optional<std::int32_t> hoveredMidi() const;
    void setHintFor(const std::optional<Cell>& cell);
    [[nodiscard]] juce::Rectangle<float> cellArea(const FretColumn& column, std::int32_t string) const;
    void setHovered(const std::optional<Cell>& cell);
    void repaintCellsOf(std::optional<std::int32_t> midi);
    [[nodiscard]] std::int32_t fretFromCapo(const Cell& cell) const;
    [[nodiscard]] FretEdit editAt(const Cell& cell) const;
    [[nodiscard]] FretClick clickAt(const Cell& cell) const;
    void updateCursor(const juce::ModifierKeys& modifiers);
    [[nodiscard]] const juce::MouseCursor& editCursor(FretEdit edit);
    void rehover();

    [[nodiscard]] juce::Rectangle<float> neckArea(const PixelGrid& pixels) const;
    [[nodiscard]] juce::Rectangle<float> columnArea(const FretColumn& column, const PixelGrid& pixels) const;
    [[nodiscard]] juce::Rectangle<float> wireArea(const FretColumn& column, const PixelGrid& pixels) const;
    [[nodiscard]] XRange capoBar(const FretColumn& column, const PixelGrid& pixels) const;
    [[nodiscard]] float rowLineTop(std::int32_t row) const;
    void paintBlockedFrets(juce::Graphics& g, const PixelGrid& pixels) const;
    void paintRowLines(juce::Graphics& g, const PixelGrid& pixels) const;
    void paintWires(juce::Graphics& g, const PixelGrid& pixels) const;
    [[nodiscard]] juce::Rectangle<float> fillArea(const FretColumn& column, std::int32_t string,
                                                  const PixelGrid& pixels) const;
    [[nodiscard]] juce::Rectangle<float> underlineArea(juce::Rectangle<float> noteArea, const PixelGrid& pixels) const;
    void paintNotes(juce::Graphics& g, const PixelGrid& pixels) const;
    void paintNote(juce::Graphics& g, const FretColumn& column, std::int32_t string, const PixelGrid& pixels,
                   const Palette& palette, const FretboardColours& colours) const;
    void paintCapoBar(juce::Graphics& g, const PixelGrid& pixels) const;
    void paintInlays(juce::Graphics& g, const PixelGrid& pixels) const;
    void paintFretNumbers(juce::Graphics& g) const;

    FretboardModel model_;
    FretboardLayout layout_;
    NoteNameGlyphs noteNames_;
    NoteNameGlyphs boldNoteNames_;
    std::int32_t availableWidth_ = 0;
    std::optional<Cell> hovered_;
    std::map<std::pair<FretEdit, std::int32_t>, juce::MouseCursor> editCursors_;
};

} // namespace guitarcomposer::plugin
