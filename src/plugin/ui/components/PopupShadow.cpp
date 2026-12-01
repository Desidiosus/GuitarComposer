// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/PopupShadow.h"

#include "plugin/ui/Depth.h"
#include "plugin/ui/Theme.h"

namespace guitarcomposer::plugin
{

PopupShadow::PopupShadow(Component& popup) : popup_(popup)
{
    setInterceptsMouseClicks(false, false);
    setAccessible(false);
    popup_.addComponentListener(this);
}

PopupShadow::~PopupShadow()
{
    popup_.removeComponentListener(this);
}

void PopupShadow::paint(juce::Graphics& g)
{
    paintPopupShadow(g, paletteOf(*this), getLocalArea(&popup_, popup_.getLocalBounds()).toFloat());
}

void PopupShadow::componentMovedOrResized(Component&, bool, bool)
{
    follow();
}

void PopupShadow::componentBroughtToFront(Component&)
{
    follow();
}

void PopupShadow::componentVisibilityChanged(Component&)
{
    follow();
}

void PopupShadow::componentParentHierarchyChanged(Component&)
{
    follow();
}

void PopupShadow::follow()
{
    auto* parent = popup_.getParentComponent();
    if (parent == nullptr)
    {
        if (auto* oldParent = getParentComponent())
        {
            oldParent->removeChildComponent(this);
        }
        return;
    }
    if (parent != getParentComponent())
    {
        parent->addChildComponent(this);
    }
    setBounds(popupShadowArea(popup_.getBounds().toFloat()).getSmallestIntegerContainer());
    toBehind(&popup_);
    setVisible(popup_.isVisible());
}

} // namespace guitarcomposer::plugin
