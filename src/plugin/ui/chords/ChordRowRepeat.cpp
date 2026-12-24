// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordPlacement.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/chords/ChordRow.h"
#include "plugin/ui/chords/ChordRowStyle.h"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace guitarcomposer::plugin
{

void ChordRow::pressSign(const std::size_t slotIndex, const float mouseDownX)
{
    const auto sign = *signAt(layout_, slotIndex);
    drag_ = {.kind = DragKind::SignPressed,
             .mouseDownX = mouseDownX,
             .sign = SignDrag{.from = sign, .target = positionOf(sign)}};
    beginDragAutoRepeat(Metrics::kAutoScrollMilliseconds);
}

void ChordRow::startSignDrag(const juce::MouseEvent& event)
{
    drag_.kind = DragKind::SignDragged;
    setHover({});
    updateCursor();
    dragSign(event);
}

void ChordRow::dragSign(const juce::MouseEvent& event)
{
    auto& sign = *drag_.sign;
    drag_.dragOffsetX = event.position.x - drag_.mouseDownX;
    const float signCentre = drawnSignSpan(layout_, sign.from).centre() + drag_.dragOffsetX;
    if (const auto target = nearestSignPosition(layout_, model_.section, model_.songMeter, sign.from, signCentre);
        target != sign.target)
    {
        sign.target = target;
        updatePreview();
        showHint();
    }
    layOutRepeatCount();
    autoScrollAt(event.position);
    repaint();
}

void ChordRow::finishSignDrag(const SignDrag& finished) const
{
    if (finished.target.slotIndex != finished.from.slotIndex)
    {
        callbacks_.onSignMove(finished.target);
    }
}

const ChordRow::SignDrag* ChordRow::currentSignDrag() const
{
    return drag_.kind == DragKind::SignDragged ? &*drag_.sign : nullptr;
}

std::optional<juce::Rectangle<std::int32_t>> ChordRow::repeatCountBounds() const
{
    if (!model_.section.repeat)
    {
        return std::nullopt;
    }
    const auto* signDrag = currentSignDrag();
    const bool endSignDragged = signDrag && signDrag->from.kind == SignKind::RepeatEnd;
    auto span = repeatCountSpanIn(endSignDragged ? layout_ : paintedLayout());
    if (!span)
    {
        return std::nullopt;
    }
    if (endSignDragged)
    {
        span->left += drag_.dragOffsetX;
    }
    const auto height = scaledLength(*this, Metrics::kRepeatCountHeight);
    return juce::Rectangle(span->left, (rulerHeight() - height) / 2, span->width, height).toNearestInt();
}

std::optional<RowSpan> ChordRow::repeatCountSpanIn(const ChordRowLayout& layout) const
{
    return repeatCountSpan(layout, static_cast<float>(repeatCount_.preferredWidth()),
                           kRulerTextInset - kRepeatCountBarNumberGap);
}

bool ChordRow::openRepeatCount()
{
    if (playing_ || !layout_.repeatSigns)
    {
        return false;
    }
    const auto endSign = signBounds(layout_.repeatSigns->end);
    scrollIntoView(endSign);
    repeatCount_.openPopup(*this, endSign.toNearestInt());
    layOutRepeatCount();
    return true;
}

void ChordRow::layOutRepeatCount()
{
    const auto bounds = repeatCountBounds();
    if (!bounds)
    {
        repeatCount_.closePopup();
        repeatCount_.setVisible(false);
        return;
    }
    repeatCount_.setBounds(*bounds);
    const auto insertButton = insertButtonBounds();
    const bool underInsertButton = insertButton && insertButton->intersects(bounds->toFloat());
    repeatCount_.setVisible(repeatCount_.isDisplayed() && !underInsertButton);
}

} // namespace guitarcomposer::plugin
