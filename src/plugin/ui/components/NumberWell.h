// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class NumberWell final : public juce::Label
{
  public:
    NumberWell();

    void paint(juce::Graphics& g) override;
    void focusGained(FocusChangeType cause) override;
    void focusLost(FocusChangeType cause) override;

  protected:
    void editorShown(juce::TextEditor* textEditor) override;
};

} // namespace guitarcomposer::plugin
