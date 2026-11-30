// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/fretboard/NoteNameGlyphs.h"

#include "plugin/Utf8Text.h"
#include "plugin/guitar/FretboardNotes.h"

#include <cstddef>

namespace guitarcomposer::plugin
{

NoteNameGlyphs NoteNameGlyphs::build(const juce::Component& component, const std::optional<theory::Scale>& scale,
                                     const theory::DisplayOptions& display, const FontWeight weight)
{
    NoteNameGlyphs glyphs;
    glyphs.font_ = scaledFont(component, Metrics::kNoteFontSize, weight);
    for (std::int32_t pitchClass = 0; pitchClass < theory::kSemitonesPerOctave; ++pitchClass)
    {
        glyphs.byPitchClass_[static_cast<std::size_t>(pitchClass)] = textOf(noteLabel(pitchClass, scale, display));
    }
    return glyphs;
}

void NoteNameGlyphs::draw(juce::Graphics& g, const std::int32_t pitchClass, const juce::Rectangle<float> area) const
{
    g.setFont(font_);
    g.drawText(byPitchClass_[static_cast<std::size_t>(pitchClass)], area, juce::Justification::centred, false);
}

} // namespace guitarcomposer::plugin
