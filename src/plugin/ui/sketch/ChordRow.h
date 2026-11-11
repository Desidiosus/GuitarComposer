// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "engine/sketch/Section.h"
#include "plugin/settings/UserSettings.h"
#include "plugin/sketch/ChordRowLayout.h"
#include "plugin/ui/sketch/ChordField.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

struct ChordRowModel
{
    sketch::Section section;
    analysis::Meter songMeter;
    std::vector<std::string> labels;
    GridStep grid = ChordRowSettings{}.grid;
};

class ChordRow final : public juce::Component
{
  public:
    struct Callbacks
    {
        std::function<void(std::size_t slot)> auditioned;
        std::function<void(std::size_t boundary)> restAdded;
        std::function<void(std::size_t slot)> deleted;
        std::function<std::optional<std::string>(std::size_t index, const std::string& typed,
                                                 const std::string& opened)>
            typed;
    };

    explicit ChordRow(Callbacks callbacks);

    void setModel(ChordRowModel model);
    void setVisibleWidth(std::int32_t width);
    [[nodiscard]] std::int32_t preferredHeight() const;

    void paint(juce::Graphics& g) override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;
    bool keyPressed(const juce::KeyPress& key) override;
    void lookAndFeelChanged() override;

  private:
    struct Hover
    {
        RowTarget target;
        std::optional<std::size_t> offeredGap;

        bool operator==(const Hover&) const = default;
    };

    void relayout();
    [[nodiscard]] double gridStepBeats() const;
    [[nodiscard]] float rulerHeight() const;
    [[nodiscard]] juce::Rectangle<float> rulerArea() const;
    [[nodiscard]] juce::Rectangle<float> gridArea() const;
    [[nodiscard]] juce::Rectangle<float> spanBounds(const RowSpan& span) const;
    [[nodiscard]] juce::Rectangle<float> blockBounds(std::size_t slot) const;
    [[nodiscard]] juce::Rectangle<float> ghostBounds() const;
    [[nodiscard]] juce::Rectangle<float> addButtonBounds(std::size_t boundary) const;
    [[nodiscard]] Hover hoverAt(juce::Point<float> position) const;
    void refreshHover();
    void setHover(Hover hover);
    void showHint();
    void select(std::optional<std::size_t> slot);
    void selectAndShow(std::size_t slot);
    void scrollToShow(juce::Rectangle<float> area);
    void showBlockMenu(std::size_t slot);
    [[nodiscard]] bool hasChordAt(std::size_t index) const;
    [[nodiscard]] bool canType(std::size_t index) const;
    [[nodiscard]] juce::Rectangle<float> typingBounds(std::size_t index) const;
    void openField(std::size_t index);
    void typeNext(std::size_t index);

    [[nodiscard]] std::span<const RowLine> linesIn(float left, float right) const;
    void paintGrid(juce::Graphics& g) const;
    void paintRuler(juce::Graphics& g) const;
    void paintBlocks(juce::Graphics& g) const;
    void paintBlock(juce::Graphics& g, std::size_t slot) const;
    void paintPastEnd(juce::Graphics& g) const;
    void paintGhost(juce::Graphics& g) const;
    void paintAddButton(juce::Graphics& g) const;

    Callbacks callbacks_;
    ChordRowModel model_;
    ChordRowLayout layout_;
    std::int32_t visibleWidth_ = 0;
    std::optional<std::size_t> selected_;
    Hover hover_;
    ChordField field_;
    std::optional<std::size_t> restJustAdded_;
};

} // namespace guitarcomposer::plugin
