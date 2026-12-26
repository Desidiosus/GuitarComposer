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

    void setViewportHovered(const bool hovered)
    {
        if (std::exchange(viewportHovered_, hovered) != hovered)
        {
            repaint();
        }
    }

    void paint(juce::Graphics& g) override
    {
        if (viewportHovered_ && canScroll())
        {
            ScrollBar::paint(g);
        }
    }

    bool hitTest(std::int32_t, std::int32_t) override { return canScroll(); }

  private:
    [[nodiscard]] bool canScroll() const { return getRangeLimit().getLength() > getCurrentRangeSize(); }

    bool viewportHovered_ = false;
};

} // namespace

HoverScrollViewport::HoverListener::HoverListener(HoverScrollViewport& owner) : owner_(owner) {}

void HoverScrollViewport::HoverListener::mouseEnter(const juce::MouseEvent&)
{
    owner_.showScrollBarWhileHovered();
}

void HoverScrollViewport::HoverListener::mouseExit(const juce::MouseEvent&)
{
    owner_.showScrollBarWhileHovered();
}

HoverScrollViewport::HoverScrollViewport()
{
    recreateScrollbars();
    setScrollBarsShown(false, true);
    addMouseListener(&hoverListener_, true);
}

HoverScrollViewport::~HoverScrollViewport()
{
    removeMouseListener(&hoverListener_);
}

juce::ScrollBar* HoverScrollViewport::createScrollBarComponent(const bool isVertical)
{
    return isVertical ? Viewport::createScrollBarComponent(true) : new HoverScrollBar();
}

void HoverScrollViewport::showScrollBarWhileHovered()
{
    if (auto* bar = dynamic_cast<HoverScrollBar*>(&getHorizontalScrollBar()))
    {
        bar->setViewportHovered(isMouseOver(true));
    }
}

} // namespace guitarcomposer::plugin
