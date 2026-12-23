// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/Theme.h"
#include "plugin/ui/chords/ChordRow.h"
#include "plugin/ui/chords/ChordRowStyle.h"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace guitarcomposer::plugin
{

std::optional<juce::Rectangle<std::int32_t>> ChordRow::repeatCountBounds() const
{
    if (!model_.section.repeat)
    {
        return std::nullopt;
    }
    auto span = repeatCountSpanIn(paintedLayout());
    if (!span)
    {
        return std::nullopt;
    }
    const auto height = scaledLength(*this, Metrics::kRepeatCountHeight);
    return juce::Rectangle(span->left, (rulerHeight() - height) / 2, span->width, height).toNearestInt();
}

std::optional<RowSpan> ChordRow::repeatCountSpanIn(const ChordRowLayout& layout) const
{
    return repeatCountSpan(layout, static_cast<float>(repeatCount_.preferredWidth()),
                           kRulerTextInset - kRepeatCountBarNumberGap);
}

bool ChordRow::isEndSign(const std::size_t signPosition) const
{
    return endSignPosition(layout_) == signPosition;
}

bool ChordRow::openRepeatCount()
{
    const auto end = endSignPosition(layout_);
    if (playing_ || !end)
    {
        return false;
    }
    const auto endSign = laneArea().withX(layout_.signs[*end].left).withWidth(layout_.signWidth);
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
