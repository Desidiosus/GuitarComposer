// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/chords/ScaleChips.h"
#include "plugin/chords/ScaleChordType.h"
#include "plugin/ui/chords/ChordCards.h"
#include "plugin/ui/components/IconButton.h"
#include "plugin/ui/components/StepperField.h"
#include "plugin/ui/components/TextLink.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

class ScaleBar final : public juce::Component
{
  public:
    struct Model
    {
        std::optional<std::string> scaleName;
        bool detected = false;
        ScaleChordType chordType = kDefaultScaleChordType;
        std::vector<ScaleChip> chips;

        bool operator==(const Model&) const = default;
    };

    struct Callbacks
    {
        std::function<void(std::span<const ScaleChip> chips)> onPlay;
        std::function<void()> onStop;
        ChordCards::Callbacks cards;
        std::function<void()> onNameClick;
        std::function<void(ScaleChordType chordType)> onChordTypeChange;
    };

    explicit ScaleBar(Callbacks callbacks);

    void setModel(Model model);
    void setPlaying(bool playing);
    [[nodiscard]] std::int32_t preferredHeight() const;

    void paint(juce::Graphics& g) override;
    void resized() override;

  private:
    struct TextAreas
    {
        juce::Rectangle<float> label;
        juce::Rectangle<float> name;
    };

    void updateHint();
    void showPlayButton();
    [[nodiscard]] juce::String nameText() const;
    [[nodiscard]] LinkLook nameLook() const;
    void showChordTypeMenu();
    void togglePlayback() const;
    void clickName() const;
    void chooseChordType(ScaleChordType chordType) const;
    void stepChordType(std::int32_t step) const;
    [[nodiscard]] juce::Rectangle<std::int32_t> contentArea() const;
    [[nodiscard]] juce::Rectangle<std::int32_t> playButtonArea() const;
    [[nodiscard]] juce::Rectangle<std::int32_t> nameColumn() const;
    [[nodiscard]] TextAreas textAreas() const;

    Callbacks callbacks_;
    Model model_;
    bool playing_ = false;
    TextLink name_;
    IconButton play_;
    ChordCards cards_;
    StepperField chordType_;
};

} // namespace guitarcomposer::plugin
