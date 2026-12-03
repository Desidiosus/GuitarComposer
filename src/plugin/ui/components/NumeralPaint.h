// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/harmony/Roman.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class ShapedNumeral
{
  public:
    ShapedNumeral() = default;
    ShapedNumeral(const theory::NumeralText& numeral, const juce::Font& font);

    void paint(juce::Graphics& g, juce::Rectangle<float> area, juce::Justification justification) const;
    [[nodiscard]] float width() const { return width_; }

  private:
    juce::Font font_{juce::FontOptions{}};
    juce::String text_;
    juce::GlyphArrangement glyphs_;
    float width_ = 0.0f;
};

} // namespace guitarcomposer::plugin
