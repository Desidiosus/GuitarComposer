// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/Scale.h"
#include "engine/theory/ScaleFinder.h"
#include "plugin/lab/LabTab.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

class ScaleFinderTab final : public LabTab
{
  public:
    explicit ScaleFinderTab(LabContext& labContext);
    ~ScaleFinderTab() override;

    void resized() override;
    void refresh() override;

  private:
    class Rows;

    enum class Selection : std::uint8_t
    {
        Keep,
        Top
    };

    struct Request
    {
        std::string notesText;
        std::string chordsText;
        bool requireChords = false;
        theory::ScaleFilters filters;

        bool operator==(const Request&) const = default;
    };

    struct Row
    {
        juce::String text;
        theory::ScaleMatch match;
    };

    struct Analysis
    {
        std::string error;
        std::vector<Row> rows;
    };

    static Analysis analyse(const Request& request, const theory::Catalogue& catalogue,
                            const theory::DisplayOptions& options);
    [[nodiscard]] Request currentRequest() const;
    void inputsChanged();
    void update(Request request, Selection selection);
    void show(Analysis analysis, Selection selection);
    void showDetails();
    void audition(std::size_t row) const;
    void useSelectedScale() const;
    [[nodiscard]] std::optional<std::size_t> selectedRow() const;
    [[nodiscard]] std::optional<theory::Scale> selectedScale() const;
    [[nodiscard]] std::optional<std::size_t> rowOf(const theory::Scale& scale) const;

    juce::Label notesLabel_;
    juce::TextEditor notesInput_;
    juce::Label chordsLabel_;
    juce::TextEditor chordsInput_;
    juce::ToggleButton requireChords_{"Scales must contain every chord"};
    juce::ComboBox rootBox_;
    juce::ComboBox familyBox_;
    juce::ComboBox moodBox_;
    juce::TextEditor searchInput_;
    juce::Label summary_;
    juce::TextButton useButton_{"Use this scale"};
    juce::ListBox list_;
    std::unique_ptr<Rows> model_;
    juce::TextEditor details_;
    std::vector<Row> rows_;
    std::optional<Request> lastRequest_;
    theory::DisplayOptions lastOptions_;
    std::vector<std::string> families_;
    std::vector<std::string> moodTags_;
};

} // namespace guitarcomposer::plugin
