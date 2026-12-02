// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/NumberWell.h"

#include "plugin/ui/FieldLook.h"
#include "plugin/ui/Theme.h"

namespace guitarcomposer::plugin
{

NumberWell::NumberWell()
{
    setJustificationType(juce::Justification::centred);
    setKeyboardType(juce::TextInputTarget::numericKeyboard);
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

void NumberWell::editorShown(juce::TextEditor* textEditor)
{
    centreTextVertically(*textEditor, getJustificationType());
    Label::editorShown(textEditor);
}

} // namespace guitarcomposer::plugin
