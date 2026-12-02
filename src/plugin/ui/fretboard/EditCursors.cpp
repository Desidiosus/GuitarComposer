// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/fretboard/EditCursors.h"

#include "BinaryData.h"
#include "plugin/ui/Theme.h"

#include <algorithm>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kLargestCursor = 48;
constexpr float kEdgeWidth = 1.5f;
constexpr float kMarginShare = 0.08f;
constexpr float kSignShare = 0.4f;
constexpr float kBarShare = 1.0f / 6.0f;
const auto kInk = juce::Colours::white;

// A white cursor needs a dark edge on the light neck too.
juce::Colour edgeColour()
{
    return paletteFor(ColourTheme::Dark).rosewood;
}

void inkWithEdge(juce::Graphics& g, const juce::Path& path)
{
    g.setColour(edgeColour());
    // Half the stroke lies under the ink.
    g.strokePath(path, juce::PathStrokeType(2.0f * kEdgeWidth, juce::PathStrokeType::curved));
    g.setColour(kInk);
    g.fillPath(path);
}

juce::Path signIn(const FretEdit edit, const juce::Rectangle<float> area)
{
    juce::Path sign;
    if (edit == FretEdit::Move)
    {
        return sign;
    }
    const auto bar = area.getWidth() * kBarShare;
    sign.addRectangle(area.withSizeKeepingCentre(area.getWidth(), bar));
    if (edit == FretEdit::Add)
    {
        sign.addRectangle(area.withSizeKeepingCentre(bar, area.getHeight()));
    }
    sign.setUsingNonZeroWinding(true);
    return sign;
}

} // namespace

juce::MouseCursor drawEditCursor(const FretEdit edit, const std::int32_t size)
{
    static const auto kPencil = iconPath(BinaryData::edit_svg, BinaryData::edit_svgSize);
    const auto pixels = std::clamp(size, 1, kLargestCursor);
    const auto side = static_cast<float>(pixels);
    const auto margin = side * kMarginShare;
    const auto pencilArea = juce::Rectangle(side, side).reduced(margin);
    const auto signSide = side * kSignShare;
    const auto signArea = juce::Rectangle(signSide, signSide)
                              .withPosition(pencilArea.getRight() - signSide, pencilArea.getBottom() - signSide);

    juce::Image image(juce::Image::ARGB, pixels, pixels, true);
    juce::Graphics g(image);
    auto pencil = kPencil;
    pencil.applyTransform(kPencil.getTransformToScaleToFit(pencilArea, true));
    inkWithEdge(g, pencil);
    inkWithEdge(g, signIn(edit, signArea));
    return {image, juce::roundToInt(pencilArea.getX()), juce::roundToInt(pencilArea.getBottom())};
}

} // namespace guitarcomposer::plugin
