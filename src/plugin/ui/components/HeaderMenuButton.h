// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class HeaderMenuButton final : public juce::Button
{
  public:
    HeaderMenuButton();

    [[nodiscard]] std::int32_t preferredWidth() const;

  protected:
    void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;
};

} // namespace guitarcomposer::plugin
