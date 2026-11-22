// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/HoverScrollViewport.h"

#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

class HoverScrollBar final : public juce::ScrollBar
{
  public:
    HoverScrollBar() : ScrollBar(false) { setAutoHide(false); }

    void setShown(const bool shown)
    {
        if (std::exchange(shown_, shown) != shown)
        {
            repaint();
        }
    }

    void paint(juce::Graphics& g) override
    {
        if (shown_ && getRangeLimit().getLength() > getCurrentRangeSize())
        {
            ScrollBar::paint(g);
        }
    }

  private:
    bool shown_ = false;
};

} // namespace

HoverScrollViewport::HoverWatch::HoverWatch(HoverScrollViewport& owner) : owner_(owner) {}

void HoverScrollViewport::HoverWatch::mouseEnter(const juce::MouseEvent&)
{
    owner_.showBarWhileHovered();
}

void HoverScrollViewport::HoverWatch::mouseExit(const juce::MouseEvent&)
{
    owner_.showBarWhileHovered();
}

HoverScrollViewport::HoverScrollViewport()
{
    recreateScrollbars();
    setScrollBarsShown(false, true);
    addMouseListener(&hoverWatch_, true);
}

HoverScrollViewport::~HoverScrollViewport()
{
    removeMouseListener(&hoverWatch_);
}

juce::ScrollBar* HoverScrollViewport::createScrollBarComponent(const bool isVertical)
{
    return isVertical ? Viewport::createScrollBarComponent(true) : new HoverScrollBar();
}

void HoverScrollViewport::showBarWhileHovered()
{
    if (auto* bar = dynamic_cast<HoverScrollBar*>(&getHorizontalScrollBar()))
    {
        bar->setShown(isMouseOver(true));
    }
}

} // namespace guitarcomposer::plugin
