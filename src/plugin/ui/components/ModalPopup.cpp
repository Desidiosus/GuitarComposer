// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/ModalPopup.h"

#include "plugin/ui/Theme.h"

namespace guitarcomposer::plugin
{

ModalPopup::ModalPopup()
{
    setWantsKeyboardFocus(true);
}

void ModalPopup::showOnTop()
{
    setVisible(true);
    toFront(true);
    grabKeyboardFocus();
}

void ModalPopup::close()
{
    setVisible(false);
}

void ModalPopup::paint(juce::Graphics& g)
{
    g.fillAll(paletteOf(*this).dim);
}

void ModalPopup::mouseDown(const juce::MouseEvent& event)
{
    if (!dialogArea().contains(event.getPosition()))
    {
        close();
    }
}

bool ModalPopup::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey)
    {
        close();
        return true;
    }
    if (dialogKeyPressed(key))
    {
        return true;
    }
    if (key.getKeyCode() == juce::KeyPress::tabKey)
    {
        return false;
    }
    // Every other key stops here so nothing edits the sketch behind the popup.
    return true;
}

} // namespace guitarcomposer::plugin
