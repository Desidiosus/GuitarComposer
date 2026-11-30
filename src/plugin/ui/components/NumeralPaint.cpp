// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/NumeralPaint.h"

#include "plugin/Utf8Text.h"
#include "plugin/ui/Theme.h"

#include <string_view>

namespace guitarcomposer::plugin
{
namespace
{

struct ShapedRun
{
    juce::GlyphArrangement glyphs;
    float width = 0.0f;
};

ShapedRun shapedRun(const std::string_view text, const juce::Font& font)
{
    ShapedRun run;
    run.glyphs.addLineOfText(font, textOf(text), 0.0f, 0.0f);
    run.width = run.glyphs.getBoundingBox(0, run.glyphs.getNumGlyphs(), true).getWidth();
    return run;
}

float raisedGap(const theory::NumeralText& numeral, const juce::Font& font)
{
    return numeral.raised.empty() ? 0.0f : font.getHeightInPoints() * Metrics::kRaisedNumeralGapScale;
}

} // namespace

void paintNumeral(juce::Graphics& g, const theory::NumeralText& numeral, const juce::Rectangle<float> area,
                  const juce::Font& font, const juce::Justification justification)
{
    const auto raisedFont = font.withPointHeight(font.getHeightInPoints() * Metrics::kRaisedNumeralScale);
    const auto base = shapedRun(numeral.base, font);
    const auto raised = shapedRun(numeral.raised, raisedFont);
    const auto target = shapedRun(numeral.target, font);
    const float gap = raisedGap(numeral, font);
    const float width = base.width + gap + raised.width + target.width;
    if (width > area.getWidth())
    {
        g.setFont(font);
        g.drawText(textOf(numeral.text()), area, justification, true);
        return;
    }

    const auto placed = justification.appliedToRectangle(juce::Rectangle<float>(width, font.getHeight()), area);
    const float baseline = placed.getY() + font.getAscent();
    const float raisedX = placed.getX() + base.width + gap;
    base.glyphs.draw(g, juce::AffineTransform::translation(placed.getX(), baseline));
    raised.glyphs.draw(g, juce::AffineTransform::translation(raisedX, placed.getY() + raisedFont.getAscent()));
    target.glyphs.draw(g, juce::AffineTransform::translation(raisedX + raised.width, baseline));
}

} // namespace guitarcomposer::plugin
