// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/NumeralPaint.h"

#include "plugin/Utf8Text.h"
#include "plugin/ui/Theme.h"

#include <string_view>

namespace guitarcomposer::plugin
{
namespace
{

float addRun(juce::GlyphArrangement& glyphs, const std::string_view text, const juce::Font& font, const float x)
{
    juce::GlyphArrangement run;
    run.addLineOfText(font, textOf(text), x, font.getAscent());
    glyphs.addGlyphArrangement(run);
    return x + run.getBoundingBox(0, run.getNumGlyphs(), true).getWidth();
}

float raisedGap(const theory::NumeralText& numeral, const juce::Font& font)
{
    return numeral.raised.empty() ? 0.0f : font.getHeightInPoints() * Metrics::kRaisedNumeralGapScale;
}

} // namespace

ShapedNumeral::ShapedNumeral(const theory::NumeralText& numeral, const juce::Font& font)
    : font_(font), text_(textOf(numeral.text()))
{
    const auto raisedFont = font.withPointHeight(font.getHeightInPoints() * Metrics::kRaisedNumeralScale);
    const float raisedX = addRun(glyphs_, numeral.base, font, 0.0f) + raisedGap(numeral, font);
    const float targetX = addRun(glyphs_, numeral.raised, raisedFont, raisedX);
    width_ = addRun(glyphs_, numeral.target, font, targetX);
}

void ShapedNumeral::paint(juce::Graphics& g, const juce::Rectangle<float> area,
                          const juce::Justification justification) const
{
    if (width_ > area.getWidth())
    {
        g.setFont(font_);
        g.drawText(text_, area, justification, true);
        return;
    }
    const auto placed = justification.appliedToRectangle(juce::Rectangle<float>(width_, font_.getHeight()), area);
    glyphs_.draw(g, juce::AffineTransform::translation(placed.getPosition()));
}

} // namespace guitarcomposer::plugin
