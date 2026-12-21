// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Hint.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace guitarcomposer::plugin
{

class StatusBar final : public juce::Component, juce::Timer
{
  public:
    StatusBar();

    void paint(juce::Graphics& g) override;
    void visibilityChanged() override;
    void timerCallback() override;

  private:
    [[nodiscard]] Hint hintUnderMouse() const;

    Hint displayedHint_;
    std::optional<Hint> hintWhenMessageDisplayed_;
};

} // namespace guitarcomposer::plugin
