// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/lab/KeyPicker.h"
#include "plugin/lab/LabTab.h"
#include "plugin/lab/ResultActions.h"
#include "plugin/lab/Voicing.h"

#include <cstdint>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

class RomanTab final : public LabTab
{
  public:
    explicit RomanTab(LabContext& labContext);

    void resized() override;
    void refresh() override;

  private:
    struct Analysis
    {
        std::string text;
        std::vector<std::vector<std::int32_t>> chords;
    };

    static Analysis analyse(const theory::Scale& key, const std::string& numeralsText, const juce::String& chordsText,
                            const theory::Catalogue& catalogue, const theory::DisplayOptions& options,
                            const guitar::VoicingSetup& setup);
    void inputsChanged();
    void update();
    std::optional<MidiClip> currentClip() const;

    KeyPicker keyPicker_;
    juce::Label numeralsLabel_;
    juce::TextEditor numeralsInput_;
    juce::Label chordsLabel_;
    juce::TextEditor chordsInput_;
    ResultActions actions_;
    juce::TextEditor output_;
    std::vector<std::vector<std::int32_t>> chordsToPlay_;
};

} // namespace guitarcomposer::plugin
