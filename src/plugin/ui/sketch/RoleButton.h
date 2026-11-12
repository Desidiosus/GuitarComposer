// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Section.h"

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace guitarcomposer::plugin
{

class RoleButton final : public juce::Button
{
  public:
    RoleButton();

    std::function<void(std::optional<sketch::SectionRole>)> onChoose;
    void setRole(std::optional<sketch::SectionRole> role);

  protected:
    void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;
    using Button::clicked;
    void clicked() override;

  private:
    std::optional<sketch::SectionRole> role_;
};

} // namespace guitarcomposer::plugin
