// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/ErrorPopup.h"

#include "plugin/ui/Depth.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/PopupRectOf.h"

#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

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

void ErrorPopup::show(Component& field, const juce::String& message, const PopupEdge edge)
{
    hasArrow_ = true;
    edge_ = edge;
    open(field, message);
}

void ErrorPopup::showWithoutArrow(Component& anchor, const juce::String& message)
{
    hasArrow_ = false;
    edge_ = PopupEdge::Left;
    open(anchor, message);
}

void ErrorPopup::open(Component& anchor, const juce::String& message)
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

    const std::int32_t padding =
        scaledToFont(anchor, Metrics::kErrorPopupPadding) + static_cast<std::int32_t>(Metrics::kOutlineWidth);
    const auto field = popupRectOf(visible);
    const auto body = placeUnderField(field, textWidth(textFont(anchor), message_) + 2 * padding,
                                      scaledToFont(anchor, Metrics::kErrorPopupHeight), edge_, Metrics::kErrorPopupGap,
                                      popupRectOf(host.getLocalBounds().reduced(Metrics::kPopupWindowMargin)));
    arrow_ = arrowTowards(field, body, Metrics::kPopupArrowWidth, Metrics::kPopupArrowStart);
    const auto bodyArea = rectangleOf(body);
    const auto bounds = popupShadowArea(bodyArea.toFloat())
                            .getSmallestIntegerContainer()
                            .getUnion(bodyArea.expanded(0, Metrics::kPopupArrowHeight +
                                                               static_cast<std::int32_t>(Metrics::kOutlineWidth)));
    body_ = bodyArea - bounds.getPosition();
    setBounds(bounds);
    setVisible(true);
}

juce::Path ErrorPopup::outlinePath() const
{
    const auto body = body_.toFloat();
    const auto left = body.getX() + static_cast<float>(arrow_.x);
    // The base overlaps the body's outline, so the outline doesn't cross the arrow.
    const auto base = body.getY() + Metrics::kOutlineWidth;
    const auto tip = body.getY() + Metrics::kOutlineWidth / 2 - static_cast<float>(Metrics::kPopupArrowHeight);
    juce::Path arrow;
    arrow.startNewSubPath(left, base);
    arrow.lineTo(left + static_cast<float>(Metrics::kPopupArrowWidth) / 2, tip);
    arrow.lineTo(left + static_cast<float>(Metrics::kPopupArrowWidth), base);
    if (arrow_.pointsDown)
    {
        arrow.applyTransform(juce::AffineTransform::scale(1.0f, -1.0f, 0.0f, body.getCentreY()));
    }
    return arrow;
}

void ErrorPopup::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    const auto body = body_.toFloat();
    paintPopupShadow(g, palette, body);
    paintPopupBox(g, palette, body, palette.errorRed);
    if (hasArrow_)
    {
        paintPopupBody(g, palette, outlinePath(), palette.errorRed);
    }
    g.setColour(palette.text);
    g.setFont(textFont(*this));
    g.drawText(message_, body_, juce::Justification::centred, false);
}

} // namespace guitarcomposer::plugin
