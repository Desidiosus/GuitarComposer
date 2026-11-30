// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/settings/UserSettings.h"

#include <array>
#include <juce_graphics/juce_graphics.h>

namespace guitarcomposer::plugin
{

struct FretboardColours
{
    juce::Colour scaleText;
    juce::Colour rootText;
    juce::Colour chordFill;
    juce::Colour onChordFill;
    juce::Colour playedFill;
    juce::Colour onPlayedFill;
};

struct Palette
{
    juce::Colour background;
    juce::Colour panel;
    juce::Colour raised;
    juce::Colour rowStripe;
    juce::Colour outline;
    juce::Colour popupOutline;
    juce::Colour text;
    juce::Colour dimText;
    juce::Colour accent;
    juce::Colour focus;
    juce::Colour selection;
    juce::Colour onSelection;
    juce::Colour control;
    juce::Colour controlHover;
    juce::Colour dim;
    juce::Colour scaleNote;
    juce::Colour scaleRoot;
    juce::Colour onScaleRoot;
    juce::Colour outsideNote;
    juce::Colour fretWire;
    juce::Colour nut;
    juce::Colour capoBar;
    juce::Colour blockedFret;
    juce::Colour inlay;
    juce::Colour hoverCell;
    juce::Colour onHoverCell;
    juce::Colour known;
    juce::Colour inScaleChord;
    juce::Colour onInScaleChord;
    juce::Colour oneNoteOutsideChord;
    juce::Colour outsideScaleChord;
    juce::Colour onChordCard;
    juce::Colour selectedOutline;
    juce::Colour pastSectionShade;
    juce::Colour error;
    juce::Colour sectionPanel;
    juce::Colour closedTab;
    juce::Colour selectedTab;
    juce::Colour tabLine;
    juce::Colour noRoleLine;
    std::array<FretboardColours, kFretboardColourCount> fretboard;
};

const FretboardColours& fretboardColours(const Palette& palette, FretboardColour colour);

const Palette& paletteFor(ColourTheme theme);

} // namespace guitarcomposer::plugin
