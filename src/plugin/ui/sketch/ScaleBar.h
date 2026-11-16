// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/sketch/ScaleChips.h"
#include "plugin/ui/components/IconButton.h"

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
        std::vector<ScaleChip> chips;

        bool operator==(const Model&) const = default;
    };

    struct Callbacks
    {
        std::function<void(std::span<const ScaleChip> chips)> played;
        std::function<void(const ScaleChip& chip)> chipClicked;
        std::function<void(const ScaleChip& chip)> dragStarted;
    };

    explicit ScaleBar(Callbacks callbacks);
    ~ScaleBar() override;

    void setModel(Model model);
    [[nodiscard]] std::int32_t preferredHeight() const;

    void paint(juce::Graphics& g) override;
    void resized() override;

  private:
    class Chip;

    struct TextAreas
    {
        juce::Rectangle<float> label;
        juce::Rectangle<float> name;
        juce::Rectangle<float> tag;
    };

    void updateHint();
    void showChips();
    [[nodiscard]] TextAreas textAreas() const;
    void layOutChips(juce::Rectangle<std::int32_t> chipArea);

    Callbacks callbacks_;
    Model model_;
    IconButton play_;
    std::vector<std::unique_ptr<Chip>> chips_;
    juce::Label chipType_;
    IconButton previousType_;
    IconButton nextType_;
};

} // namespace guitarcomposer::plugin
