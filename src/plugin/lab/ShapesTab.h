// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Ranking.h"
#include "plugin/lab/LabTab.h"
#include "plugin/lab/ResultActions.h"
#include "plugin/lab/Voicing.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

class ShapesTab final : public LabTab
{
  public:
    explicit ShapesTab(LabContext& labContext);
    ~ShapesTab() override;

    void resized() override;
    void refresh() override;

  private:
    class ShapeGrid;
    class CapoRows;

    struct CapoRow
    {
        std::optional<int> capo;
        std::string text;
    };

    struct CapoInput
    {
        std::string progression;
        guitar::Profile profile;
        guitar::KnownShapes known;
        theory::DisplayOptions options;

        bool operator==(const CapoInput&) const = default;
    };

    struct Analysis
    {
        std::string name;
        std::string error;
        bool isChord = false;
        std::vector<guitar::RankedShape> shapes;
    };

    static Analysis analyse(const std::string& chordText, const theory::Catalogue& catalogue,
                            const theory::DisplayOptions& options, const guitar::Setup& setup);
    static std::vector<CapoRow> capoRowsFor(const std::string& progressionText,
                                            const theory::Catalogue& catalogue,
                                            const theory::DisplayOptions& options,
                                            const guitar::Setup& setup);
    void requestAnalysis();
    void requestCapoRows(const theory::Catalogue& catalogue, const guitar::Setup& guitarSetup,
                         const theory::DisplayOptions& options);
    void show(Analysis analysis);
    void showCapoRows(std::vector<CapoRow> rows);
    void select(std::size_t index);
    void scrollToSelected();
    void showDetails();
    void toggleKnown() const;
    void showProfile(const guitar::Profile& profile);
    void profileEdited() const;
    void applyCapo(int capo) const;
    void layOutGrid() const;
    std::optional<MidiClip> currentClip() const;

    juce::Label hint_;
    juce::TextEditor input_;
    juce::Label chordName_;
    juce::ComboBox highestFret_;
    juce::ComboBox maxSpan_;
    juce::ComboBox maxFingers_;
    juce::ComboBox style_;
    juce::ComboBox difficulty_;
    juce::ToggleButton partial_{"Partial shapes"};
    juce::ToggleButton region_{"Fret region"};
    juce::ComboBox regionLow_;
    juce::ComboBox regionHigh_;
    ResultActions actions_;
    juce::Viewport viewport_;
    std::unique_ptr<ShapeGrid> grid_;
    juce::TextEditor details_;
    juce::TextButton knownButton_{"Mark known"};
    juce::Label capoLabel_;
    juce::TextEditor progression_;
    juce::ListBox capoList_;
    std::unique_ptr<CapoRows> capoModel_;

    guitar::Setup setup_;
    std::vector<guitar::RankedShape> shapes_;
    std::optional<std::size_t> selected_;
    std::vector<CapoRow> capoRows_;
    Requests capoRequests_;
    std::optional<CapoInput> requestedCapoInput_;
    std::string name_;
};

} // namespace guitarcomposer::plugin
