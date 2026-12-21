// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/ModalPopup.h"

#include "plugin/ui/Theme.h"

namespace guitarcomposer::plugin
{

ModalPopup::ModalPopup()
{
    setWantsKeyboardFocus(true);
    setFocusContainerType(FocusContainerType::keyboardFocusContainer);
}

void ModalPopup::showOnTop()
{
    setVisible(true);
    toFront(true);
    grabKeyboardFocus();
}

void ModalPopup::showOverWindowOf(const Component& anchor)
{
    auto& host = popupHostOf(anchor);
    if (getParentComponent() != &host)
    {
        host.addChildComponent(this);
    }
    coversWindow_ = true;
    setBounds(host.getLocalBounds());
    showOnTop();
}

void ModalPopup::moveFocusIntoDialog(const bool forwards)
{
    if (const auto controls = createKeyboardFocusTraverser()->getAllComponents(this); !controls.empty())
    {
        (forwards ? controls.front() : controls.back())->grabKeyboardFocus();
    }
}

void ModalPopup::close()
{
    setVisible(false);
}

void ModalPopup::parentSizeChanged()
{
    if (coversWindow_ && isVisible())
    {
        setBounds(getParentComponent()->getLocalBounds());
    }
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
        if (!hasKeyboardFocus(false))
        {
            return false;
        }
        moveFocusIntoDialog(!key.getModifiers().isShiftDown());
        return true;
    }
    // Every other key stops here so nothing edits the session behind the popup.
    return true;
}

} // namespace guitarcomposer::plugin
