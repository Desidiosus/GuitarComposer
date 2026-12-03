// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/harmony/Suggest.h"
#include "plugin/sketch/ScaleChips.h"
#include "plugin/ui/components/HoverScrollViewport.h"
#include "plugin/ui/components/IconButton.h"
#include "plugin/ui/components/SiblingShadow.h"
#include "plugin/ui/components/ValueChoice.h"
#include "plugin/ui/sketch/ChordCards.h"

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
        theory::SuggestionPool pool = theory::SuggestionPool::InScale;
        std::vector<ScaleChip> chips;
        bool hasScale = true;

        bool operator==(const Model&) const = default;
    };

    struct Callbacks
    {
        std::function<void(theory::SuggestionPool pool)> poolChosen;
        std::function<void()> closed;
        ChordCards::Callbacks cards;
    };

    explicit NextChordPopup(Callbacks callbacks);

    void setModel(Model model);
    [[nodiscard]] juce::Point<std::int32_t> preferredSize() const;

    void paint(juce::Graphics& g) override;
    void resized() override;

  private:
    [[nodiscard]] juce::String emptyText() const;
    [[nodiscard]] std::int32_t cardsWidth() const;

    Callbacks callbacks_;
    Model model_;
    ValueChoice<theory::SuggestionPool> pool_{
        {{.value = theory::SuggestionPool::InScale, .option = juce::String("In scale")},
         {.value = theory::SuggestionPool::Chromatic, .option = juce::String("Chromatic")}}};
    IconButton close_;
    ChordCards cards_;
    HoverScrollViewport viewport_;
    SiblingShadow shadow_{*this, kPopupShadowStyle};
    juce::Rectangle<std::int32_t> titleArea_;
    juce::Rectangle<std::int32_t> cardRow_;
};

} // namespace guitarcomposer::plugin
