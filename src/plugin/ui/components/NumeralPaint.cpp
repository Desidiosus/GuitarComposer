// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/NumeralPaint.h"

#include "plugin/Utf8Text.h"
#include "plugin/ui/Theme.h"

#include <string_view>

namespace guitarcomposer::plugin
{
namespace
{

float appendText(juce::GlyphArrangement& glyphs, const std::string_view text, const juce::Font& font, const float x)
{
    juce::GlyphArrangement textGlyphs;
    textGlyphs.addLineOfText(font, textOf(text), x, font.getAscent());
    glyphs.addGlyphArrangement(textGlyphs);
    return x + textGlyphs.getBoundingBox(0, textGlyphs.getNumGlyphs(), true).getWidth();
}

float superscriptGap(const theory::NumeralText& numeral, const juce::Font& font)
{
    return numeral.suffix.empty() ? 0.0f : font.getHeightInPoints() * Metrics::kNumeralSuperscriptGapScale;
}

} // namespace

ShapedNumeral::ShapedNumeral(const theory::NumeralText& numeral, const juce::Font& font)
    : font_(font), text_(textOf(numeral.text()))
{
    const auto superscriptFont = font.withPointHeight(font.getHeightInPoints() * Metrics::kNumeralSuperscriptScale);
    const float superscriptX = appendText(glyphs_, numeral.base, font, 0.0f) + superscriptGap(numeral, font);
    const float targetX = appendText(glyphs_, numeral.suffix, superscriptFont, superscriptX);
    width_ = appendText(glyphs_, numeral.target, font, targetX);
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
    const auto textArea = justification.appliedToRectangle(juce::Rectangle(width_, font_.getHeight()), area);
    glyphs_.draw(g, juce::AffineTransform::translation(textArea.getPosition()));
}

} // namespace guitarcomposer::plugin
