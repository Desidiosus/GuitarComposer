// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class ErrorPopup final : public juce::Component
{
  public:
    ErrorPopup();

    void show(juce::Component& anchor, const juce::String& message);
    void dismiss();

    void paint(juce::Graphics& g) override;

  private:
    juce::String message_;
};

} // namespace guitarcomposer::plugin
