// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/ChordColours.h"

#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

ChordColours onFill(const Palette& palette, const juce::Colour fill, const juce::Colour text)
{
    return {.fill = fill, .name = text, .numeral = text.withAlpha(palette.numeralAlpha)};
}

} // namespace

ChordColours chordColours(const Palette& palette, const ScaleFit fit)
{
    switch (fit)
    {
    case ScaleFit::Inside:
        return onFill(palette, palette.cream, palette.onCream);
    case ScaleFit::OneNoteOutside:
        return onFill(palette, palette.tan, palette.onTan);
    case ScaleFit::Outside:
        return onFill(palette, palette.umber, palette.onUmber);
    }
    std::unreachable();
}

} // namespace guitarcomposer::plugin
