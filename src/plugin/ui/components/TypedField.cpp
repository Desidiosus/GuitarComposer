// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/TypedField.h"

#include "plugin/ui/FieldLook.h"
#include "plugin/ui/Theme.h"

#include <utility>

namespace guitarcomposer::plugin
{

TypedField::TypedField(Callbacks callbacks) : callbacks_(std::move(callbacks))
{
    setEditable(false, true, false);
    setJustificationType(juce::Justification::centred);
}

void TypedField::setTextUnlessTyping(const juce::String& text)
{
    if (!isBeingEdited())
    {
        setText(text, juce::dontSendNotification);
    }
}

void TypedField::paint(juce::Graphics& g)
{
    if (isBeingEdited())
    {
        return;
    }
    g.setColour(findColour(textColourId));
    g.setFont(getFont());
    g.drawText(getText(), getLocalBounds(), getJustificationType(), true);
}

void TypedField::inputAttemptWhenModal()
{
    if (auto* textEditor = getCurrentTextEditor(); textEditor != nullptr && callbacks_.problem(textEditor->getText()))
    {
        textEditorEscapeKeyPressed(*textEditor);
        return;
    }
    Label::inputAttemptWhenModal();
}

void TypedField::textEditorTextChanged(juce::TextEditor& textEditor)
{
    popup_.dismiss();
    setFieldProblem(textEditor, false);
    Label::textEditorTextChanged(textEditor);
}

void TypedField::textEditorReturnKeyPressed(juce::TextEditor& textEditor)
{
    if (const auto problem = callbacks_.problem(textEditor.getText()))
    {
        if (const bool stillTyping = textEditor.hasKeyboardFocus(true); stillTyping)
        {
            setFieldProblem(textEditor, true);
            popup_.show(textEditor, *problem);
        }
        else
        {
            textEditorEscapeKeyPressed(textEditor);
        }
        return;
    }
    Label::textEditorReturnKeyPressed(textEditor);
}

void TypedField::textWasEdited()
{
    callbacks_.onCommit(getText());
}

void TypedField::editorShown(juce::TextEditor* textEditor)
{
    centreTextVertically(*textEditor, juce::Justification::centred);
    textEditor->selectAll();
}

void TypedField::editorAboutToBeHidden(juce::TextEditor*)
{
    popup_.dismiss();
    restoreFocusLater();
}

// Keyboard shortcuts stop working if closing the editor leaves nothing focused.
void TypedField::restoreFocusLater()
{
    juce::MessageManager::callAsync(
        [field = SafePointer(this)]
        {
            if (field == nullptr || getCurrentlyFocusedComponent() != nullptr)
            {
                return;
            }
            for (auto* parent = field->getParentComponent(); parent != nullptr; parent = parent->getParentComponent())
            {
                if (parent->getWantsKeyboardFocus())
                {
                    parent->grabKeyboardFocus();
                    return;
                }
            }
        });
}

void TypedField::enablementChanged()
{
    Label::enablementChanged();
    style();
}

void TypedField::lookAndFeelChanged()
{
    Label::lookAndFeelChanged();
    style();
}

void TypedField::parentHierarchyChanged()
{
    style();
}

void TypedField::style()
{
    const auto& palette = paletteOf(*this);
    setFont(textFont(*this));
    setColour(textColourId, isEnabled() ? palette.text : palette.secondaryText);
}

} // namespace guitarcomposer::plugin
