// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/sketch/ScaleChips.h"
#include "plugin/sketch/ScaleColour.h"
#include "plugin/ui/components/IconButton.h"
#include "plugin/ui/sketch/ChordCards.h"

#include <array>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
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
        ScaleColour colour = kDefaultScaleColour;
        std::vector<ScaleChip> chips;

        bool operator==(const Model&) const = default;
    };

    struct Callbacks
    {
        std::function<void(std::span<const ScaleChip> chips)> played;
        ChordCards::Callbacks cards;
        std::function<void()> nameClicked;
        std::function<void(ScaleColour colour)> colourChosen;
    };

    explicit ScaleBar(Callbacks callbacks);
    ~ScaleBar() override;

    void setModel(Model model);
    [[nodiscard]] std::int32_t preferredHeight() const;

    void paint(juce::Graphics& g) override;
    void resized() override;

  private:
    class TextLink;

    struct LinkLook
    {
        juce::Font font;
        juce::String text;
        juce::Colour colour;
        juce::Justification justification;
        std::int32_t inset = 0;
    };

    struct TextAreas
    {
        juce::Rectangle<float> label;
        juce::Rectangle<float> name;
    };

    [[nodiscard]] std::array<Component*, 3> colourControls();
    void updateHint();
    [[nodiscard]] juce::Font nameFont() const;
    [[nodiscard]] juce::String nameText() const;
    [[nodiscard]] LinkLook nameLook() const;
    [[nodiscard]] LinkLook chipTypeLook() const;
    void showColourMenu();
    void clickName() const;
    void chooseColour(ScaleColour colour) const;
    [[nodiscard]] juce::Rectangle<std::int32_t> contentArea() const;
    [[nodiscard]] juce::Rectangle<std::int32_t> playSlot() const;
    [[nodiscard]] juce::Rectangle<std::int32_t> nameColumn() const;
    [[nodiscard]] TextAreas textAreas() const;

    Callbacks callbacks_;
    Model model_;
    std::unique_ptr<TextLink> name_;
    IconButton play_;
    ChordCards cards_;
    std::unique_ptr<TextLink> chipType_;
    IconButton previousType_;
    IconButton nextType_;
};

} // namespace guitarcomposer::plugin
