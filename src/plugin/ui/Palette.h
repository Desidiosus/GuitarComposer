// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/settings/UserSettings.h"

#include <array>
#include <juce_graphics/juce_graphics.h>

namespace guitarcomposer::plugin
{

struct FretboardColours
{
    juce::Colour scaleNote;
    juce::Colour rootNote;
    juce::Colour chordFill;
    juce::Colour onChordFill;
    juce::Colour playedFill;
    juce::Colour onPlayedFill;
};

struct Palette
{
    juce::Colour rosewood;
    juce::Colour ebony;
    juce::Colour panel;
    juce::Colour rowStripe;
    juce::Colour outline;
    juce::Colour popupOutline;
    juce::Colour bone;
    juce::Colour parchment;
    juce::Colour amber;
    juce::Colour focus;
    juce::Colour selectedRow;
    juce::Colour onSelectedRow;
    juce::Colour toggleOn;
    juce::Colour onToggleOn;
    juce::Colour choiceOn;
    juce::Colour onChoiceOn;
    juce::Colour control;
    juce::Colour controlHover;
    juce::Colour dim;
    juce::Colour scaleNote;
    juce::Colour scaleRoot;
    juce::Colour onScaleRoot;
    juce::Colour outsideNote;
    juce::Colour fretWire;
    juce::Colour boneNut;
    juce::Colour capoBar;
    juce::Colour blockedFret;
    juce::Colour inlay;
    juce::Colour hoverCell;
    juce::Colour onHoverCell;
    juce::Colour known;
    juce::Colour cream;
    juce::Colour onCream;
    juce::Colour tan;
    juce::Colour onTan;
    juce::Colour umber;
    juce::Colour onUmber;
    juce::Colour selectionRing;
    juce::Colour dropTarget;
    juce::Colour pastSectionShade;
    juce::Colour errorRed;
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
