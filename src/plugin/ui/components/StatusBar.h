// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Hint.h"

#include <juce_gui_basics/juce_gui_basics.h>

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
    Hint displayedHint_;
};

} // namespace guitarcomposer::plugin
