// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class NumberField final : public juce::Label
{
  public:
    explicit NumberField(std::int32_t largestNumber);

    /// Gets the typed number when typing ends. The field keeps displaying its old number until its owner
    /// sets the new one.
    std::function<void(std::int32_t)> onNumberChange;
    void setNumber(std::int32_t number);

    void paint(juce::Graphics& g) override;
    void focusGained(FocusChangeType cause) override;
    void focusLost(FocusChangeType cause) override;
    void lookAndFeelChanged() override;
    void parentHierarchyChanged() override;

  protected:
    void editorShown(juce::TextEditor* textEditor) override;
    void textWasEdited() override;

  private:
    std::int32_t maxDigits_;
    std::int32_t number_ = 0;
};

} // namespace guitarcomposer::plugin
