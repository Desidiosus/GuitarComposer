// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Hint.h"
#include "plugin/ui/components/IconButton.h"

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class SearchField final : public juce::Component
{
  public:
    SearchField(juce::String placeholder, const Hint& hint, std::function<void(const juce::String&)> onChange);

    void resized() override;
    void lookAndFeelChanged() override;
    void parentHierarchyChanged() override;

  private:
    void textChanged();
    void clear();

    juce::String placeholder_;
    std::function<void(const juce::String&)> onChange_;
    juce::TextEditor editor_;
    IconButton clear_;
};

} // namespace guitarcomposer::plugin
