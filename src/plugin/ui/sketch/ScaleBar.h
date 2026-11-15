// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <string>

namespace guitarcomposer::plugin
{

class ScaleBar final : public juce::Component
{
  public:
    struct Model
    {
        std::optional<std::string> scaleName;
        bool detected = false;

        bool operator==(const Model&) const = default;
    };

    ScaleBar();

    void setModel(Model model);
    [[nodiscard]] std::int32_t preferredHeight() const;

    void paint(juce::Graphics& g) override;

  private:
    void updateHint();
    void paintDetectedTag(juce::Graphics& g, juce::Rectangle<float> area) const;

    Model model_;
};

} // namespace guitarcomposer::plugin
