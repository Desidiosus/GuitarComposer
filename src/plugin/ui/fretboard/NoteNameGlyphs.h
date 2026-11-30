// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Constants.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/scales/Scale.h"
#include "plugin/ui/Theme.h"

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
                                const theory::DisplayOptions& display, FontWeight weight);

    void draw(juce::Graphics& g, std::int32_t pitchClass, juce::Rectangle<float> area) const;

  private:
    juce::Font font_{juce::FontOptions{}};
    std::array<juce::String, theory::kSemitonesPerOctave> byPitchClass_;
};

} // namespace guitarcomposer::plugin
