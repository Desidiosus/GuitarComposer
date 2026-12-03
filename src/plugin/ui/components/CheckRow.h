// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/PixelGrid.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class CheckRow final : public juce::Button
{
  public:
    explicit CheckRow(const juce::String& label = {});

    [[nodiscard]] std::int32_t preferredWidth() const;
    [[nodiscard]] std::int32_t boxStart() const;

  protected:
    void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;

  private:
    void paintRow(juce::Graphics& g, bool isMouseOver) const;
    void paintBox(juce::Graphics& g, const PixelGrid& grid, bool isMouseOver) const;
    [[nodiscard]] juce::Rectangle<float> boxArea(const PixelGrid& grid) const;
    [[nodiscard]] std::int32_t boxSide() const;
    [[nodiscard]] std::int32_t labelStart() const;
};

} // namespace guitarcomposer::plugin
