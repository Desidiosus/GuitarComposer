// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/Depth.h"

#include "plugin/ui/Metrics.h"
#include "plugin/ui/Palette.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

struct SoftShadow
{
    juce::Point<float> offset;
    float blur = 0.0f;
};

constexpr SoftShadow kBarShadow{.offset = {0.0f, 2.0f}, .blur = 6.0f};
constexpr SoftShadow kSidePanelShadow{.offset = {2.0f, 0.0f}, .blur = 6.0f};
constexpr SoftShadow kNeckShadow{.offset = {0.0f, 2.0f}, .blur = 6.0f};
constexpr SoftShadow kFieldShadow{.offset = {0.0f, 2.0f}, .blur = 3.0f};
constexpr SoftShadow kCheckBoxShadow{.offset = {0.0f, 1.0f}, .blur = 2.0f};
constexpr SoftShadow kPopupShadow{.offset = {0.0f, 8.0f}, .blur = 24.0f};

// A CSS blur of n pixels is a Gaussian with a standard deviation of n / 2.
constexpr float kSigmaPerBlur = 0.5f;
constexpr float kReachInSigmas = 2.6f;
constexpr std::int32_t kGradientSteps = 12;
constexpr float kSmallShadowOuterAlpha = 0.25f;
constexpr float kSmallShadowInnerAlpha = 0.45f;
constexpr float kSmallShadowDrop = 1.0f;
constexpr float kSmallShadowSpread = 1.0f;

float sigmaOf(const SoftShadow& shadow)
{
    return shadow.blur * kSigmaPerBlur;
}

float reachOf(const SoftShadow& shadow)
{
    return sigmaOf(shadow) * kReachInSigmas;
}

float offsetReach(const SoftShadow& shadow)
{
    return std::max(std::abs(shadow.offset.x), std::abs(shadow.offset.y));
}

juce::Rectangle<float> shadowArea(const juce::Rectangle<float> area, const SoftShadow& shadow)
{
    return (area + shadow.offset).expanded(reachOf(shadow));
}

float blurredEdgeAlpha(const float depthInside, const float sigma)
{
    return 0.5f * std::erfc(-depthInside / (sigma * std::numbers::sqrt2_v<float>));
}

juce::ColourGradient shadowStops(const juce::Colour colour, const float length, const float edgeDepth,
                                 const float sigma)
{
    juce::ColourGradient gradient;
    for (std::int32_t step = 0; step <= kGradientSteps; ++step)
    {
        const auto share = static_cast<float>(step) / static_cast<float>(kGradientSteps);
        gradient.addColour(share, colour.withMultipliedAlpha(blurredEdgeAlpha(edgeDepth - share * length, sigma)));
    }
    return gradient;
}

bool isVisible(const juce::Graphics& g, const juce::Rectangle<float> area)
{
    return !area.isEmpty() && g.clipRegionIntersects(area.getSmallestIntegerContainer());
}

void fillShadowPart(juce::Graphics& g, const juce::ColourGradient& stops, const juce::Rectangle<float> part,
                    const juce::Point<float> from, const juce::Point<float> to)
{
    if (!isVisible(g, part))
    {
        return;
    }
    auto gradient = stops;
    gradient.point1 = from;
    gradient.point2 = to;
    g.setGradientFill(gradient);
    g.fillRect(part);
}

juce::Path roundedPath(const juce::Rectangle<float> area, const float radius)
{
    juce::Path path;
    path.addRoundedRectangle(area, radius);
    return path;
}

void paintOuterShadow(juce::Graphics& g, const juce::Rectangle<float> area, const float radius,
                      const juce::Colour colour, const SoftShadow& shadow)
{
    const auto outer = shadowArea(area, shadow);
    if (!isVisible(g, outer))
    {
        return;
    }
    const juce::Graphics::ScopedSaveState state(g);
    // The raised shape covers these parts anyway.
    g.excludeClipRegion(area.reduced(radius, 0.0f).toNearestInt());
    g.excludeClipRegion(area.reduced(0.0f, radius).toNearestInt());
    // Starting deeper than the offset leaves no gap between the raised shape and its shadow.
    const auto inset = std::max(radius, offsetReach(shadow));
    const auto corner = inset + reachOf(shadow);
    const auto inner = (area + shadow.offset).reduced(inset);
    auto stops = shadowStops(colour, corner, inset, sigmaOf(shadow));
    fillShadowPart(g, stops, {inner.getX(), outer.getY(), inner.getWidth(), corner}, inner.getTopLeft(),
                   {inner.getX(), outer.getY()});
    fillShadowPart(g, stops, {inner.getX(), inner.getBottom(), inner.getWidth(), corner}, inner.getBottomLeft(),
                   {inner.getX(), outer.getBottom()});
    fillShadowPart(g, stops, {outer.getX(), inner.getY(), corner, inner.getHeight()}, inner.getTopLeft(),
                   {outer.getX(), inner.getY()});
    fillShadowPart(g, stops, {inner.getRight(), inner.getY(), corner, inner.getHeight()}, inner.getTopRight(),
                   {outer.getRight(), inner.getY()});
    stops.isRadial = true;
    for (const auto& [centre, outwards] :
         {std::pair(inner.getTopLeft(), outer.getTopLeft()), std::pair(inner.getTopRight(), outer.getTopRight()),
          std::pair(inner.getBottomLeft(), outer.getBottomLeft()),
          std::pair(inner.getBottomRight(), outer.getBottomRight())})
    {
        fillShadowPart(g, stops, juce::Rectangle(centre, outwards), centre, centre.withX(outwards.x));
    }
}

void paintInnerShadow(juce::Graphics& g, const juce::Rectangle<float> area, const float radius,
                      const juce::Colour colour, const SoftShadow& shadow)
{
    const auto reach = reachOf(shadow);
    const auto hole = area + shadow.offset;
    const auto stops = shadowStops(colour, 2.0f * reach, reach, sigmaOf(shadow));
    const juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(roundedPath(area, radius));
    const auto topLeft = hole.getTopLeft();
    const auto bottomRight = hole.getBottomRight();
    fillShadowPart(g, stops, area.withBottom(topLeft.y + reach), topLeft.translated(0.0f, -reach),
                   topLeft.translated(0.0f, reach));
    fillShadowPart(g, stops, area.withTop(bottomRight.y - reach), bottomRight.translated(0.0f, reach),
                   bottomRight.translated(0.0f, -reach));
    fillShadowPart(g, stops, area.withRight(topLeft.x + reach), topLeft.translated(-reach, 0.0f),
                   topLeft.translated(reach, 0.0f));
    fillShadowPart(g, stops, area.withLeft(bottomRight.x - reach), bottomRight.translated(reach, 0.0f),
                   bottomRight.translated(-reach, 0.0f));
}

void fillBarEnds(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> area)
{
    const auto shape = roundedPath(area, Metrics::kCornerRadius);
    for (const auto end :
         {area.withHeight(Metrics::kCornerRadius), area.withTop(area.getBottom() - Metrics::kCornerRadius)})
    {
        const juce::Graphics::ScopedSaveState state(g);
        g.reduceClipRegion(end.toNearestInt());
        g.setGradientFill(
            juce::ColourGradient::vertical(palette.barTop, area.getY(), palette.barBottom, area.getBottom()));
        g.fillPath(shape);
    }
}

// Flat rows keep repaints of the bar fast.
void fillBarMiddle(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> area)
{
    constexpr float kRowHeight = 1.0f;
    const auto middle = area.reduced(0.0f, Metrics::kCornerRadius);
    for (float y = middle.getY(); y < middle.getBottom(); y += kRowHeight)
    {
        const auto share = (y + kRowHeight / 2.0f - area.getY()) / area.getHeight();
        g.setColour(palette.barTop.interpolatedWith(palette.barBottom, share));
        // Each row overlaps the next to avoid gaps at fractional scales.
        g.fillRect(middle.withY(y).withBottom(std::min(y + 2 * kRowHeight, middle.getBottom())));
    }
}

void paintLitTop(juce::Graphics& g, const juce::Rectangle<float> area, const float radius, const juce::Colour colour)
{
    const juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(area.withHeight(Metrics::kOutlineWidth).getSmallestIntegerContainer());
    g.setColour(colour);
    g.fillRoundedRectangle(area, radius);
}

// Filling only the bottom keeps repaints fast.
void paintLitEdgeBelow(juce::Graphics& g, const juce::Rectangle<float> area, const float radius,
                       const juce::Colour colour)
{
    const auto shifted = area.translated(0.0f, Metrics::kOutlineWidth);
    const juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(shifted.withTop(shifted.getBottom() - radius - Metrics::kOutlineWidth).toNearestInt());
    g.setColour(colour);
    g.fillRoundedRectangle(shifted, radius);
}

void paintSunken(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> area, const float radius,
                 const juce::Colour fill)
{
    paintLitEdgeBelow(g, area, radius, palette.bevelLight);
    g.setColour(fill);
    g.fillRoundedRectangle(area, radius);
    paintInnerShadow(g, area, radius, palette.bevelDark, kFieldShadow);
}

void paintSmallShadow(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> area, const float radius)
{
    g.setColour(palette.bevelDark.withMultipliedAlpha(kSmallShadowOuterAlpha));
    g.fillRoundedRectangle(smallShadowArea(area), radius + kSmallShadowSpread);
    g.setColour(palette.bevelDark.withMultipliedAlpha(kSmallShadowInnerAlpha));
    g.fillRoundedRectangle(area.translated(0.0f, kSmallShadowDrop), radius);
}

void paintRaisedCell(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> area,
                     const juce::Colour fill, const juce::Colour light)
{
    paintSmallShadow(g, palette, area, Metrics::kCellFillRadius);
    g.setColour(fill);
    g.fillRoundedRectangle(area, Metrics::kCellFillRadius);
    paintLitTop(g, area, Metrics::kCellFillRadius, light);
}

} // namespace

juce::Rectangle<float> smallShadowArea(const juce::Rectangle<float> area)
{
    return area.translated(0.0f, kSmallShadowDrop).expanded(kSmallShadowSpread);
}

juce::Rectangle<float> barShadowArea(const juce::Rectangle<float> bar)
{
    return bar.getUnion(shadowArea(bar, kBarShadow));
}

void paintBarShadow(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> bar)
{
    paintOuterShadow(g, bar, Metrics::kCornerRadius, palette.bevelDark, kBarShadow);
}

void paintRaisedBar(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> area)
{
    fillBarEnds(g, palette, area);
    fillBarMiddle(g, palette, area);
    paintLitTop(g, area, Metrics::kCornerRadius, palette.bevelLight);
}

void paintSidePanel(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> panel)
{
    constexpr float kSquareCorners = 0.0f;
    paintOuterShadow(g, panel, kSquareCorners, palette.bevelDark, kSidePanelShadow);
    const juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(panel.toNearestInt());
    paintRaisedBar(g, palette, panel.withWidth(panel.getWidth() + Metrics::kCornerRadius));
}

juce::Rectangle<float> popupShadowArea(const juce::Rectangle<float> popup)
{
    return popup.getUnion(shadowArea(popup, kPopupShadow));
}

void paintPopupShadow(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> popup)
{
    paintOuterShadow(g, popup, Metrics::kCornerRadius, palette.popupShadow, kPopupShadow);
}

void paintSunkenNeck(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> neck)
{
    paintLitEdgeBelow(g, neck, Metrics::kCellFillRadius, palette.bevelLight);
    g.setColour(palette.neck);
    g.fillRoundedRectangle(neck, Metrics::kCellFillRadius);
}

void paintNeckShadow(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> neck)
{
    paintInnerShadow(g, neck, Metrics::kCellFillRadius, palette.bevelDark, kNeckShadow);
}

void paintSunkenField(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> field)
{
    paintSunken(g, palette, field, Metrics::kControlRadius, palette.well);
}

void paintSunkenTrack(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> track,
                      const juce::Colour fill)
{
    paintSunken(g, palette, track, track.getHeight() / 2, fill);
}

void paintCheckBoxWell(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> box)
{
    g.setColour(palette.well);
    g.fillRoundedRectangle(box, Metrics::kCheckBoxRadius);
    paintInnerShadow(g, box.reduced(Metrics::kOutlineWidth), Metrics::kCheckBoxRadius - Metrics::kOutlineWidth,
                     palette.bevelDark, kCheckBoxShadow);
}

void paintFingertip(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> area,
                    const juce::Colour fill)
{
    paintRaisedCell(g, palette, area, fill, palette.fingertipLight);
}

void paintChosenTile(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> tile)
{
    paintRaisedCell(g, palette, tile, palette.choiceOn, palette.choiceLight);
}

void paintRaisedKnob(juce::Graphics& g, const Palette& palette, const juce::Rectangle<float> knob,
                     const juce::Colour fill)
{
    paintSmallShadow(g, palette, knob, knob.getHeight() / 2);
    g.setColour(fill);
    g.fillEllipse(knob);
}

} // namespace guitarcomposer::plugin
