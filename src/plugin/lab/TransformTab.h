// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Voicing.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/Transposition.h"
#include "engine/theory/scales/Scale.h"
#include "plugin/lab/KeyPicker.h"
#include "plugin/lab/LabSettings.h"
#include "plugin/lab/LabTab.h"
#include "plugin/lab/ResultActions.h"

#include <cstdint>
#include <expected>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

class TransformTab final : public LabTab
{
  public:
    explicit TransformTab(LabContext& labContext);

    void resized() override;
    void refresh() override;

  private:
    struct Request
    {
        theory::Scale key;
        theory::Scale targetKey;
        std::string chordsText;
        TransformOperation operation;
        std::int32_t semitones;
    };

    struct Analysis
    {
        std::string text;
        std::vector<std::vector<std::int32_t>> chords;
    };

    static Analysis analyse(const Request& request, const theory::Catalogue& catalogue,
                            const theory::DisplayOptions& options, const guitar::VoicingSetup& setup);
    static std::expected<theory::Progression, std::string>
    transformed(const std::vector<theory::Chord>& chords, const Request& request, theory::Accidentals accidentals);
    [[nodiscard]] TransformOperation operation() const;
    [[nodiscard]] std::int32_t semitones() const;
    void inputsChanged();
    void showRelevantControls();
    void update();
    std::optional<MidiClip> currentClip() const;

    KeyPicker keyPicker_;
    juce::Label chordsLabel_;
    juce::TextEditor chordsInput_;
    juce::ComboBox operationBox_;
    juce::ComboBox semitonesBox_;
    juce::Label toLabel_;
    KeyPicker targetPicker_;
    ResultActions actions_;
    juce::TextEditor output_;
    std::vector<std::vector<std::int32_t>> chordsToPlay_;
};

} // namespace guitarcomposer::plugin
