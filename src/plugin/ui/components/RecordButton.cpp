// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/RecordButton.h"

#include "plugin/ui/Depth.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/WordButton.h"

namespace guitarcomposer::plugin
{

RecordButton::RecordButton() : Button("Record")
{
    setMouseClickGrabsKeyboardFocus(false);
}

void RecordButton::paintButton(juce::Graphics& g, const bool isMouseOver, const bool isButtonDown)
{
    const auto& palette = paletteOf(*this);
    const auto pixels = pixelGridOf(g, *this);
    const auto area = snappedToPixels(pixels, getLocalBounds().toFloat());
    const bool recording = getToggleState();
    if (isButtonDown)
    {
        paintPressedHeaderButtonFill(g, palette, area, palette.recordingButton);
    }
    else
    {
        paintHeaderButtonFill(g, palette, area,
                              recording ? palette.recordingButton
                                        : wordButtonFill(palette, WordButtonStyle::Raised, false, isMouseOver));
    }
    if (recording)
    {
        g.setColour(palette.recordingOutline);
        strokeInside(g, area, Metrics::kControlRadius, pixels.size(Metrics::kOutlineWidth));
    }
    g.setColour(recording ? palette.errorRed : palette.text);
    const auto iconSide = iconSideFor(*this, Metrics::kHeaderIconSize);
    fillIcon(g, recordIcon(), area.withSizeKeepingCentre(iconSide, iconSide));
}

} // namespace guitarcomposer::plugin
