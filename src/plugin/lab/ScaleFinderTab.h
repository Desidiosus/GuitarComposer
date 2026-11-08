// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/scales/ScaleFinder.h"
#include "plugin/lab/LabTab.h"
#include "plugin/lab/ScaleList.h"

#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

class ScaleFinderTab final : public LabTab
{
  public:
    explicit ScaleFinderTab(LabContext& labContext);

    void resized() override;
    void refresh() override;

  private:
    struct Request
    {
        std::string notesText;
        std::string chordsText;
        bool requireChords = false;
        theory::ScaleFilters filters;

        bool operator==(const Request&) const = default;
    };

    struct Analysis
    {
        std::string error;
        std::vector<ScaleList::Row> rows;
    };

    static Analysis analyse(const Request& request, const theory::Catalogue& catalogue,
                            const theory::DisplayOptions& options);
    [[nodiscard]] Request currentRequest() const;
    void inputsChanged();
    void update(Request request, ScaleList::Selection selection);
    void show(Analysis analysis, ScaleList::Selection selection);

    juce::Label notesLabel_;
    juce::TextEditor notesInput_;
    juce::Label chordsLabel_;
    juce::TextEditor chordsInput_;
    juce::ToggleButton requireChords_{"Scales must contain every chord"};
    juce::ComboBox rootBox_;
    juce::ComboBox familyBox_;
    juce::ComboBox moodBox_;
    juce::TextEditor searchInput_;
    ScaleList scaleList_;
    std::optional<Request> lastRequest_;
    theory::DisplayOptions lastOptions_;
    std::vector<std::string> families_;
    std::vector<std::string> moodTags_;
};

} // namespace guitarcomposer::plugin
