// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class PopupShadow final : public juce::Component, juce::ComponentListener
{
  public:
    /// Adds itself to the parent of \p popup, right behind it.
    explicit PopupShadow(Component& popup);
    ~PopupShadow() override;

    void paint(juce::Graphics& g) override;

  private:
    void componentMovedOrResized(Component& component, bool wasMoved, bool wasResized) override;
    void componentBroughtToFront(Component& component) override;
    void componentVisibilityChanged(Component& component) override;
    void componentParentHierarchyChanged(Component& component) override;

    void follow();

    Component& popup_;
};

} // namespace guitarcomposer::plugin
