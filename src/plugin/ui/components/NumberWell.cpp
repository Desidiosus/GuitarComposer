// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/NumberWell.h"

#include "plugin/ui/FieldLook.h"
#include "plugin/ui/Theme.h"

namespace guitarcomposer::plugin
{

NumberWell::NumberWell(const std::int32_t largestNumber) : maxDigits_(juce::String(largestNumber).length())
{
    setJustificationType(juce::Justification::centred);
    setKeyboardType(juce::TextInputTarget::numericKeyboard);
    setEditable(true, false, false);
    setMouseCursor(juce::MouseCursor::IBeamCursor);
    showNumber(number_);
}

void NumberWell::showNumber(const std::int32_t number)
{
    number_ = number;
    setText(juce::String(number), juce::dontSendNotification);
}

void NumberWell::paint(juce::Graphics& g)
{
    if (isBeingEdited())
    {
        return;
    }
    const auto look = fieldLookOf(*this);
    const auto area = getLocalBounds().toFloat();
    look.paintWell(g, area);
    look.paintEdge(g, area, fieldEdgeOf(*this));
    look.paintValue(g, *this, FieldLook::wellArea(area));
}

void NumberWell::focusGained(const FocusChangeType cause)
{
    Label::focusGained(cause);
    repaint();
}

void NumberWell::focusLost(const FocusChangeType cause)
{
    Label::focusLost(cause);
    repaint();
}

void NumberWell::lookAndFeelChanged()
{
    Label::lookAndFeelChanged();
    setFont(textFont(*this));
}

void NumberWell::parentHierarchyChanged()
{
    setFont(textFont(*this));
}

void NumberWell::editorShown(juce::TextEditor* textEditor)
{
    textEditor->setInputRestrictions(maxDigits_, "0123456789");
    centreTextVertically(*textEditor, getJustificationType());
    Label::editorShown(textEditor);
}

void NumberWell::textWasEdited()
{
    const auto typed = getText();
    showNumber(number_);
    if (typed.isNotEmpty() && onNumberTyped)
    {
        onNumberTyped(typed.getIntValue());
    }
}

} // namespace guitarcomposer::plugin
