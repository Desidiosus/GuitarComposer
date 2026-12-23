// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/harmony/Suggest.h"
#include "plugin/chords/ScaleChips.h"
#include "plugin/ui/chords/ChordCards.h"
#include "plugin/ui/components/IconButton.h"
#include "plugin/ui/components/SiblingShadow.h"
#include "plugin/ui/components/ValueChoice.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

inline constexpr auto kNextChordIdeasLabel = "Next chord ideas";

class NextChordPopup final : public juce::Component
{
  public:
    struct Model
    {
        std::optional<std::string> seedName;
        theory::SuggestionScope scope = theory::SuggestionScope::InScale;
        std::vector<ScaleChip> chips;
        bool hasScale = true;

        bool operator==(const Model&) const = default;
    };

    struct Callbacks
    {
        std::function<void(theory::SuggestionScope scope)> onScopeChange;
        std::function<void()> onClose;
        ChordCards::Callbacks cards;
    };

    explicit NextChordPopup(Callbacks callbacks);

    void setModel(Model model);
    [[nodiscard]] std::int32_t preferredHeight() const;

    void paint(juce::Graphics& g) override;
    void resized() override;

  private:
    [[nodiscard]] juce::String emptyText() const;

    Callbacks callbacks_;
    Model model_;
    ValueChoice<theory::SuggestionScope> scope_{
        {{.value = theory::SuggestionScope::InScale, .option = juce::String("In scale")},
         {.value = theory::SuggestionScope::Chromatic, .option = juce::String("Chromatic")}}};
    IconButton close_;
    ChordCards cards_;
    SiblingShadow shadow_{*this, kPopupShadowStyle};
};

} // namespace guitarcomposer::plugin
