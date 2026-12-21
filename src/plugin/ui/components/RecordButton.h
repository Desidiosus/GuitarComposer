// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class RecordButton final : public juce::Button
{
  public:
    RecordButton();

  protected:
    void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;
};

} // namespace guitarcomposer::plugin
