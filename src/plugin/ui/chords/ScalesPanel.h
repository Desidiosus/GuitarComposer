// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/scales/Scale.h"
#include "plugin/chords/ScaleRows.h"
#include "plugin/chords/SectionSelection.h"
#include "plugin/ui/chords/WorkAreaPanel.h"
#include "plugin/ui/components/HeaderMenuButton.h"
#include "plugin/ui/components/SearchField.h"
#include "plugin/ui/components/ValueMenu.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

struct Palette;

class ScalesPanel final : public juce::Component, juce::ListBoxModel
{
  public:
    struct Model
    {
        std::vector<ScaleRow> rows;
        std::optional<theory::Scale> current;
        std::string ranking;
        AvailableDetectSources detect;
    };

    struct Callbacks
    {
        std::function<void(const theory::ScaleFilters& filters)> onFiltersChange;
        std::function<void(const theory::Scale& scale)> onPick;
        std::function<void(const theory::Scale& scale)> onAudition;
        std::function<void()> onAuditionStop;
        std::function<void(DetectSource source)> onDetect;
        std::function<void(WorkAreaPanel panel)> onPanelChange;
    };

    ScalesPanel(Callbacks callbacks, const theory::Catalogue& catalogue);

    void setModel(Model model);
    void setStatus(std::optional<theory::Scale> current, std::string ranking, AvailableDetectSources detect);
    void setPlayingScale(std::optional<theory::Scale> scale);
    void scrollToCurrentScale();
    [[nodiscard]] juce::Rectangle<std::int32_t> headerArea() const;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void parentHierarchyChanged() override;
    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;

    std::int32_t getNumRows() override;
    void paintListBoxItem(std::int32_t row, juce::Graphics& g, std::int32_t width, std::int32_t height,
                          bool rowIsSelected) override;
    void listBoxItemClicked(std::int32_t row, const juce::MouseEvent& event) override;
    void listWasScrolled() override;

  private:
    struct Columns
    {
        juce::Rectangle<std::int32_t> play;
        juce::Rectangle<std::int32_t> scale;
        juce::Rectangle<std::int32_t> notesFit;
        juce::Rectangle<std::int32_t> chordsFit;
        juce::Rectangle<std::int32_t> mode;
        juce::Rectangle<std::int32_t> brightness;
    };

    void notifyFilters() const;
    void togglePlayback(const theory::Scale& scale) const;
    void layOutHeader(juce::Rectangle<std::int32_t> content);
    void showDetectMenu();
    void refreshHover();
    void setHoveredRow(std::optional<std::int32_t> row);
    [[nodiscard]] Columns columnsIn(juce::Rectangle<std::int32_t> area) const;
    [[nodiscard]] std::int32_t rowWidth() const;
    [[nodiscard]] std::optional<std::int32_t> findCurrentRow() const;
    [[nodiscard]] const ScaleRow* rowAt(std::int32_t row) const;
    void drawInColumn(const juce::Graphics& g, const juce::String& text, juce::Rectangle<std::int32_t> column) const;
    void paintNoScalesText(juce::Graphics& g) const;
    void paintCurrentRowBackground(juce::Graphics& g, const Palette& palette, juce::Rectangle<float> area) const;
    void paintBrightness(juce::Graphics& g, juce::Rectangle<std::int32_t> column, double brightness,
                         juce::Colour trackColour, juce::Colour markerColour) const;

    Callbacks callbacks_;
    HeaderMenuButton panelMenuButton_;
    Model model_;
    std::optional<std::int32_t> currentRow_;
    std::optional<std::int32_t> hoveredRow_;
    std::optional<theory::Scale> playing_;
    theory::ScaleFilters filters_;
    SearchField search_{"Search scales",
                        {.label = "Search", .text = "Find scales by name, like Dorian or blues."},
                        [this](const juce::String& text)
                        {
                            filters_.nameSearch = text.toStdString();
                            notifyFilters();
                        }};
    ValueMenu<std::optional<std::int32_t>> root_;
    ValueMenu<std::string> family_;
    juce::TextButton detect_;
    juce::ListBox list_;
    juce::Rectangle<std::int32_t> header_;
    juce::Rectangle<std::int32_t> rootLabel_;
    juce::Rectangle<std::int32_t> familyLabel_;
    juce::Rectangle<std::int32_t> rankingArea_;
    juce::Rectangle<std::int32_t> columnHeader_;
};

} // namespace guitarcomposer::plugin
