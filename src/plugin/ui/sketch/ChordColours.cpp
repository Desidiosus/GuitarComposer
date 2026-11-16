// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/ChordColours.h"

#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

ChordColours onFill(const juce::Colour fill, const juce::Colour text)
{
    return {.fill = fill, .name = text, .numeral = text.withAlpha(Metrics::kOnFillNumeralAlpha)};
}

} // namespace

ChordColours chordColours(const Palette& palette, const ScaleFit fit)
{
    switch (fit)
    {
    case ScaleFit::Inside:
        return onFill(palette.inScaleChord, palette.onInScaleChord);
    case ScaleFit::OneNoteOutside:
        return onFill(palette.oneNoteOutsideChord, palette.onChordCard);
    case ScaleFit::Outside:
        return onFill(palette.outsideScaleChord, palette.onChordCard);
    }
    std::unreachable();
}

} // namespace guitarcomposer::plugin
