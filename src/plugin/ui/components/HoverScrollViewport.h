// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

/// Reserves space for the horizontal bar so content doesn't shift. The bar appears only while hovered and scrollable.
class HoverScrollViewport final : public juce::Viewport
{
  public:
    HoverScrollViewport();
    ~HoverScrollViewport() override;

  protected:
    juce::ScrollBar* createScrollBarComponent(bool isVertical) override;

  private:
    class HoverWatch final : public juce::MouseListener
    {
      public:
        explicit HoverWatch(HoverScrollViewport& owner);

        void mouseEnter(const juce::MouseEvent& event) override;
        void mouseExit(const juce::MouseEvent& event) override;

      private:
        HoverScrollViewport& owner_;
    };

    void showBarWhileHovered();

    HoverWatch hoverWatch_{*this};
};

} // namespace guitarcomposer::plugin
