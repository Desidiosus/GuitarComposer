// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/lab/LabTab.h"
#include "plugin/lab/ResultActions.h"
#include "plugin/lab/Voicing.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

class ChordTab final : public LabTab
{
  public:
    explicit ChordTab(LabContext& labContext);

    void resized() override;
    void refresh() override;

  private:
    struct Analysis
    {
        std::vector<std::int32_t> notes;
        std::string name;
        std::string details;
        std::string error;
        std::int32_t errorColumn = -1;
    };

    static Analysis analyse(const std::string& text, const theory::Catalogue& catalogue, theory::DisplayOptions options,
                            const guitar::VoicingSetup& setup);
    void requestAnalysis();
    void show(const Analysis& analysis);
    std::optional<MidiClip> currentClip() const;

    juce::Label hint_;
    juce::TextEditor input_;
    juce::Label caret_;
    juce::TextEditor details_;
    ResultActions actions_;
    std::vector<std::int32_t> notes_;
    std::string chordName_;
};

} // namespace guitarcomposer::plugin
