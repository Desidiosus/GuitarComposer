// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Chord.h"
#include "plugin/lab/LabTab.h"
#include "plugin/lab/ResultActions.h"

#include <optional>
#include <string>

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
        std::optional<theory::Chord> chord;
        std::string name;
        std::string details;
        std::string error;
        int errorColumn = -1;
    };

    static Analysis analyse(const std::string& text, const theory::Catalogue& catalogue,
                            theory::DisplayOptions options);
    void requestAnalysis();
    void show(const Analysis& analysis);
    std::optional<MidiClip> currentClip() const;

    juce::Label hint_;
    juce::TextEditor input_;
    juce::Label caret_;
    juce::TextEditor details_;
    ResultActions actions_;
    std::optional<theory::Chord> chord_;
    std::string chordName_;
    int latestRequest_ = 0;
};

} // namespace guitarcomposer::plugin
