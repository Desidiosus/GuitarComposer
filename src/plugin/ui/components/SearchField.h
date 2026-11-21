// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Hint.h"

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class SearchField final : public juce::Component
{
  public:
    SearchField(juce::String placeholder, const Hint& hint, std::function<void(const juce::String&)> changed);

    void resized() override;
    void lookAndFeelChanged() override;
    void parentHierarchyChanged() override;

  private:
    class ClearButton final : public juce::Button
    {
      public:
        ClearButton();

      protected:
        void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;
    };

    void textChanged();
    void clear();

    juce::String placeholder_;
    std::function<void(const juce::String&)> changed_;
    juce::TextEditor editor_;
    ClearButton clear_;
};

} // namespace guitarcomposer::plugin
