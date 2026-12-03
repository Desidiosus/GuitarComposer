// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/ErrorPopup.h"

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace guitarcomposer::plugin
{

class TypedField final : public juce::Label
{
  public:
    struct Callbacks
    {
        /// The returned text is shown to the user.
        std::function<std::optional<juce::String>(const juce::String&)> problem;
        std::function<void(const juce::String&)> committed;
    };

    explicit TypedField(Callbacks callbacks);

    /// Does nothing while the user is typing in the field.
    void show(const juce::String& text);

    void paint(juce::Graphics& g) override;
    void enablementChanged() override;
    void lookAndFeelChanged() override;
    void parentHierarchyChanged() override;
    void inputAttemptWhenModal() override;

  protected:
    void textEditorTextChanged(juce::TextEditor& textEditor) override;
    void textEditorReturnKeyPressed(juce::TextEditor& textEditor) override;
    void textWasEdited() override;
    void editorShown(juce::TextEditor* textEditor) override;
    void editorAboutToBeHidden(juce::TextEditor* textEditor) override;

  private:
    void handFocusBackLater();
    void style();

    Callbacks callbacks_;
    ErrorPopup popup_;
};

} // namespace guitarcomposer::plugin
