// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/ErrorPopup.h"

#include "plugin/ui/Theme.h"
#include "plugin/ui/components/PopupRectOf.h"

#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kPadding = 10;
constexpr std::int32_t kGap = 8;
constexpr float kFillDarkening = 0.75f;

juce::Rectangle<std::int32_t> visibleAreaIn(const juce::Component& host, const juce::Component& anchor)
{
    auto area = host.getLocalArea(&anchor, anchor.getLocalBounds());
    for (const auto* parent = anchor.getParentComponent(); parent != nullptr && parent != &host;
         parent = parent->getParentComponent())
    {
        area = area.getIntersection(host.getLocalArea(parent, parent->getLocalBounds()));
    }
    return area;
}

} // namespace

ErrorPopup::AnchorWatcher::AnchorWatcher(Component& anchor, std::function<void()> changed)
    : ComponentMovementWatcher(&anchor), changed_(std::move(changed))
{
}

void ErrorPopup::AnchorWatcher::componentMovedOrResized(bool, bool)
{
    changed_();
}

void ErrorPopup::AnchorWatcher::componentPeerChanged()
{
    changed_();
}

void ErrorPopup::AnchorWatcher::componentVisibilityChanged()
{
    changed_();
}

ErrorPopup::ErrorPopup()
{
    setInterceptsMouseClicks(false, false);
}

ErrorPopup::~ErrorPopup() = default;

void ErrorPopup::show(Component& anchor, const juce::String& message)
{
    message_ = message;
    if (anchor_ != &anchor)
    {
        anchor_ = &anchor;
        watcher_ = std::make_unique<AnchorWatcher>(anchor, [this] { place(); });
    }
    toFront(false);
    place();
    repaint();
}

void ErrorPopup::dismiss()
{
    watcher_.reset();
    anchor_ = nullptr;
    setVisible(false);
}

void ErrorPopup::place()
{
    if (anchor_ == nullptr)
    {
        return;
    }
    const auto& anchor = *anchor_;
    auto& host = popupHostOf(anchor);
    if (getParentComponent() != &host)
    {
        host.addChildComponent(this);
    }

    const auto visible = visibleAreaIn(host, anchor);
    if (!anchor.isShowing() || visible.isEmpty())
    {
        setVisible(false);
        return;
    }

    const auto font = smallFont(anchor);
    const std::int32_t width = textWidth(font, message_) + 2 * widthForFont(anchor, kPadding);
    const std::int32_t height = juce::roundToInt(font.getHeight()) + widthForFont(anchor, kPadding);
    const auto anchorArea = host.getLocalArea(&anchor, anchor.getLocalBounds());
    const std::int32_t gap = widthForFont(anchor, kGap);
    const bool roomBelow = anchorArea.getBottom() + gap + height <= host.getHeight();
    const std::int32_t y = roomBelow ? anchorArea.getBottom() + gap : anchorArea.getY() - gap - height;
    const std::int32_t x = juce::jlimit(0, juce::jmax(0, host.getWidth() - width), visible.getX());

    setBounds(x, y, width, height);
    setVisible(true);
}

void ErrorPopup::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    const auto area = getLocalBounds().toFloat().reduced(Metrics::kOutlineWidth / 2);
    g.setColour(palette.errorRed.interpolatedWith(palette.ebony, kFillDarkening));
    g.fillRoundedRectangle(area, Metrics::kCornerRadius);
    g.setColour(palette.errorRed);
    g.drawRoundedRectangle(area, Metrics::kCornerRadius, Metrics::kOutlineWidth);
    g.setColour(palette.bone);
    g.setFont(smallFont(*this));
    g.drawText(message_, getLocalBounds(), juce::Justification::centred, false);
}

} // namespace guitarcomposer::plugin
