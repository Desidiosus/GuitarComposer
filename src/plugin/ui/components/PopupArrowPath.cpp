// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/PopupArrowPath.h"

#include "plugin/ui/Metrics.h"

namespace guitarcomposer::plugin
{

juce::Path popupArrowPath(const juce::Rectangle<float> body, const PopupArrow arrow)
{
    const auto left = body.getX() + static_cast<float>(arrow.x);
    // The base overlaps the body's outline, so the outline doesn't cross the arrow.
    const auto base = body.getY() + Metrics::kOutlineWidth;
    const auto tip = body.getY() + Metrics::kOutlineWidth / 2 - static_cast<float>(Metrics::kPopupArrowHeight);
    juce::Path path;
    path.startNewSubPath(left, base);
    path.lineTo(left + static_cast<float>(Metrics::kPopupArrowWidth) / 2, tip);
    path.lineTo(left + static_cast<float>(Metrics::kPopupArrowWidth), base);
    if (arrow.pointsDown)
    {
        path.applyTransform(juce::AffineTransform::scale(1.0f, -1.0f, 0.0f, body.getCentreY()));
    }
    return path;
}

} // namespace guitarcomposer::plugin
