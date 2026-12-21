// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/NumberField.h"

#include "plugin/ui/FieldLook.h"
#include "plugin/ui/Theme.h"

namespace guitarcomposer::plugin
{

NumberField::NumberField(const std::int32_t largestNumber) : maxDigits_(juce::String(largestNumber).length())
{
    setJustificationType(juce::Justification::centred);
    setKeyboardType(juce::TextInputTarget::numericKeyboard);
    setEditable(true, false, false);
    setMouseCursor(juce::MouseCursor::IBeamCursor);
    showNumber(number_);
}

void NumberField::showNumber(const std::int32_t number)
{
    number_ = number;
    setText(juce::String(number), juce::dontSendNotification);
}

void NumberField::paint(juce::Graphics& g)
{
    if (isBeingEdited())
    {
        return;
    }
    const auto look = fieldLookOf(*this);
    const auto area = getLocalBounds().toFloat();
    look.paintField(g, area, *this);
    look.paintValue(g, *this, FieldLook::sunkenArea(area));
}

void NumberField::focusGained(const FocusChangeType cause)
{
    Label::focusGained(cause);
    repaint();
}

void NumberField::focusLost(const FocusChangeType cause)
{
    Label::focusLost(cause);
    repaint();
}

void NumberField::lookAndFeelChanged()
{
    Label::lookAndFeelChanged();
    setFont(textFont(*this));
}

void NumberField::parentHierarchyChanged()
{
    setFont(textFont(*this));
}

void NumberField::editorShown(juce::TextEditor* textEditor)
{
    textEditor->setInputRestrictions(maxDigits_, "0123456789");
    centreTextVertically(*textEditor, getJustificationType());
    Label::editorShown(textEditor);
}

void NumberField::textWasEdited()
{
    const auto typed = getText();
    showNumber(number_);
    if (typed.isNotEmpty() && onNumberTyped)
    {
        onNumberTyped(typed.getIntValue());
    }
}

} // namespace guitarcomposer::plugin
