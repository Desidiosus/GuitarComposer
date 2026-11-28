// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>
#include <limits>
#include <memory>
#include <ranges>
#include <vector>

namespace guitarcomposer::plugin
{

class ToggleChip final : public juce::Button
{
  public:
    explicit ToggleChip(const juce::String& label = {});

  protected:
    void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;

  private:
    void paintChip(juce::Graphics& g, bool isMouseOver) const;
};

std::int32_t chipWidth(const juce::Component& component, const juce::String& text);

std::vector<juce::Rectangle<std::int32_t>>
chipRowBounds(const std::vector<std::int32_t>& widths, std::int32_t gap,
              std::int32_t rowWidth = std::numeric_limits<std::int32_t>::max());

inline juce::Button& chipButton(juce::Button& button)
{
    return button;
}

inline const juce::Button& chipButton(const juce::Button& button)
{
    return button;
}

template <typename ButtonType> ButtonType& chipButton(const std::unique_ptr<ButtonType>& button)
{
    return *button;
}

template <typename Buttons>
std::vector<juce::Rectangle<std::int32_t>>
chipRowBounds(const juce::Component& owner, const Buttons& buttons, const std::int32_t gap,
              const std::int32_t rowWidth = std::numeric_limits<std::int32_t>::max())
{
    return chipRowBounds(buttons |
                             std::views::transform([&owner](const auto& button)
                                                   { return chipWidth(owner, chipButton(button).getButtonText()); }) |
                             std::ranges::to<std::vector>(),
                         gap, rowWidth);
}

template <typename Buttons> void placeChips(Buttons& buttons, const std::vector<juce::Rectangle<std::int32_t>>& bounds)
{
    for (auto&& [button, area] : std::views::zip(buttons, bounds))
    {
        chipButton(button).setBounds(area);
    }
}

} // namespace guitarcomposer::plugin
