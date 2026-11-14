// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/fretboard/NoteNameGlyphs.h"

#include "plugin/guitar/FretboardNotes.h"
#include "plugin/ui/Theme.h"

#include <cstddef>

namespace guitarcomposer::plugin
{

NoteNameGlyphs NoteNameGlyphs::build(const juce::Component& component, const std::optional<theory::Scale>& scale,
                                     const theory::DisplayOptions& display, const NoteWeight weight)
{
    const auto weighted = [weight](const juce::Font& font)
    { return weight == NoteWeight::Bold ? font.boldened() : font; };
    NoteNameGlyphs glyphs;
    glyphs.letterFont_ = weighted(fontOfHeight(component, Metrics::kNoteFontHeight));
    glyphs.accidentalFont_ = weighted(fontOfHeight(component, Metrics::kNoteFontHeight * Metrics::kAccidentalScale));
    for (std::int32_t pitchClass = 0; pitchClass < theory::kSemitonesPerOctave; ++pitchClass)
    {
        const auto label = noteLabel(pitchClass, scale, display);
        // ReSharper disable once CppUseStructuredBinding
        auto& name = glyphs.byPitchClass_[static_cast<std::size_t>(pitchClass)];
        name.letter = juce::String::fromUTF8(label.data(), 1);
        name.accidental = juce::String::fromUTF8(label.data() + 1, static_cast<std::int32_t>(label.size()) - 1);
        name.letterWidth = static_cast<float>(textWidth(glyphs.letterFont_, name.letter));
        name.accidentalWidth =
            name.accidental.isEmpty() ? 0.0f : static_cast<float>(textWidth(glyphs.accidentalFont_, name.accidental));
    }
    return glyphs;
}

void NoteNameGlyphs::draw(juce::Graphics& g, const std::int32_t pitchClass, const juce::Rectangle<float> area) const
{
    // ReSharper disable once CppUseStructuredBinding
    const auto& name = byPitchClass_[static_cast<std::size_t>(pitchClass)];
    auto text = area.withSizeKeepingCentre(name.letterWidth + name.accidentalWidth, area.getHeight());
    g.setFont(letterFont_);
    g.drawText(name.letter, text.removeFromLeft(name.letterWidth), juce::Justification::centred, false);
    g.setFont(accidentalFont_);
    g.drawText(name.accidental, text, juce::Justification::centred, false);
}

} // namespace guitarcomposer::plugin
