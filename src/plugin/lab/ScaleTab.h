// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/lab/KeyPicker.h"
#include "plugin/lab/LabTab.h"
#include "plugin/lab/ResultActions.h"
#include "plugin/lab/Voicing.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

class ScaleTab final : public LabTab
{
  public:
    explicit ScaleTab(LabContext& labContext);

    void resized() override;
    void refresh() override;

  private:
    struct Analysis
    {
        std::string text;
        std::vector<std::vector<std::int32_t>> chords;
        double beatsPerChord = 2.0;
        juce::String clipName;
    };

    static Analysis analyse(const theory::Scale& key, std::optional<std::int32_t> stackIndex, std::int32_t degreeNumber,
                            const theory::Catalogue& catalogue, const theory::DisplayOptions& options,
                            const guitar::VoicingSetup& setup);
    void showDegrees(std::int32_t wanted);
    void selectionChanged();
    void update();
    std::optional<MidiClip> currentClip() const;

    KeyPicker keyPicker_;
    juce::ComboBox stack_;
    juce::ComboBox degree_;
    ResultActions actions_;
    juce::TextEditor details_;
    std::vector<std::vector<std::int32_t>> chordsToPlay_;
    double beatsPerChord_ = 2.0;
    juce::String clipName_;
};

} // namespace guitarcomposer::plugin
