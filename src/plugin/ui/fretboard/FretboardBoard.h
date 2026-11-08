// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Tuning.h"
#include "engine/guitar/shapes/Shape.h"
#include "engine/theory/Constants.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/scales/Scale.h"
#include "plugin/guitar/FretboardLayout.h"
#include "plugin/state/InstrumentState.h"

#include <array>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace guitarcomposer::plugin
{

struct Palette;

struct FretboardModel
{
    guitar::Tuning tuning = guitar::standardTuning();
    NeckSetup neck;
    std::int32_t highestCapo = kHighestCapo;
    std::optional<theory::Scale> scale;
    guitar::Shape chord;
    theory::DisplayOptions display;

    bool operator==(const FretboardModel&) const = default;
};

struct FretClick
{
    // 0 is the thickest string.
    std::int32_t string = 0;
    // Counted from the capo, like guitar::Shape.
    std::int32_t fret = 0;
    std::int32_t midi = 0;
};

class FretboardBoard final : public juce::Component
{
  public:
    FretboardBoard();

    void setModel(FretboardModel model);
    void setAvailableWidth(std::int32_t width);
    [[nodiscard]] std::int32_t preferredHeight() const;

    std::function<void(const FretClick&)> onClick;

    void paint(juce::Graphics& g) override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseDown(const juce::MouseEvent& event) override;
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
    [[nodiscard]] std::int32_t rowOf(std::int32_t string) const;
    [[nodiscard]] std::optional<Cell> cellAt(juce::Point<float> position) const;
    [[nodiscard]] std::int32_t midiAt(const Cell& cell) const;
    [[nodiscard]] bool isChordNote(const Cell& cell) const;
    void showHint(const std::optional<Cell>& cell);
    [[nodiscard]] juce::Rectangle<float> cellArea(const FretColumn& column, std::int32_t string) const;
    [[nodiscard]] juce::Rectangle<std::int32_t> cellBounds(const Cell& cell) const;
    void setHovered(const std::optional<Cell>& cell);

    void paintColumns(juce::Graphics& g) const;
    void paintRowLines(juce::Graphics& g) const;
    struct NoteName
    {
        juce::String letter;
        juce::String accidental;
        float letterWidth = 0.0f;
        float accidentalWidth = 0.0f;
    };
    struct NoteNames
    {
        juce::Font letterFont{juce::FontOptions{}};
        juce::Font accidentalFont{juce::FontOptions{}};
        std::array<NoteName, theory::kSemitonesPerOctave> byPitchClass;
    };

    [[nodiscard]] NoteNames buildNoteNames() const;
    void paintNotes(juce::Graphics& g) const;
    void paintNote(juce::Graphics& g, const FretColumn& column, std::int32_t string, const Palette& palette) const;
    void paintCapoBar(juce::Graphics& g) const;
    void paintInlays(juce::Graphics& g) const;
    void paintFretNumbers(juce::Graphics& g) const;

    FretboardModel model_;
    FretboardLayout layout_;
    NoteNames noteNames_;
    float noteChipWidth_ = 0.0f;
    std::int32_t availableWidth_ = 0;
    std::optional<Cell> hovered_;
};

} // namespace guitarcomposer::plugin
