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
    glyphs.octaveFont_ = scaledFont(component, Metrics::kOctaveFontSize, weight);
    glyphs.octaveOffset_ = juce::Point(Metrics::kOctaveGap, Metrics::kOctaveOffsetY) * fontScaleOf(component);
    for (std::int32_t pitchClass = 0; pitchClass < theory::kSemitonesPerOctave; ++pitchClass)
    {
        const auto text = textOf(noteLabel(pitchClass, scale, display));
        glyphs.byPitchClass_[static_cast<std::size_t>(pitchClass)] = {
            .text = text, .width = juce::GlyphArrangement::getStringWidth(glyphs.font_, text)};
    }
    return glyphs;
}

void NoteNameGlyphs::draw(juce::Graphics& g, const std::int32_t pitchClass, const juce::Rectangle<float> area,
                          const std::optional<std::int32_t> octave) const
{
    const auto& name = byPitchClass_[static_cast<std::size_t>(pitchClass)];
    g.setFont(font_);
    g.drawText(name.text, area, juce::Justification::centred, false);
    if (octave)
    {
        const auto baseline = area.getCentreY() + (font_.getAscent() - font_.getDescent()) / 2.0f;
        drawOctave(g, *octave, juce::Point(area.getCentreX() + name.width / 2.0f, baseline) + octaveOffset_);
    }
}

void NoteNameGlyphs::drawOctave(juce::Graphics& g, const std::int32_t octave, const juce::Point<float> position) const
{
    const juce::Graphics::ScopedSaveState state(g);
    g.addTransform(juce::AffineTransform::translation(position));
    g.setFont(octaveFont_);
    g.drawSingleLineText(juce::String(octave), 0, 0);
}

} // namespace guitarcomposer::plugin
