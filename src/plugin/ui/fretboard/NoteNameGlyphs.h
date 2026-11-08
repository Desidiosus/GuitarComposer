// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Constants.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/scales/Scale.h"

#include <array>
#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace guitarcomposer::plugin
{

class NoteNameGlyphs
{
  public:
    static NoteNameGlyphs build(const juce::Component& component, const std::optional<theory::Scale>& scale,
                                const theory::DisplayOptions& display);

    void draw(juce::Graphics& g, std::int32_t pitchClass, juce::Rectangle<float> area) const;

  private:
    struct NoteName
    {
        juce::String letter;
        juce::String accidental;
        float letterWidth = 0.0f;
        float accidentalWidth = 0.0f;
    };

    juce::Font letterFont_{juce::FontOptions{}};
    juce::Font accidentalFont_{juce::FontOptions{}};
    std::array<NoteName, theory::kSemitonesPerOctave> byPitchClass_;
};

} // namespace guitarcomposer::plugin
