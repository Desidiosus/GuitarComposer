// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/session/Section.h"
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
    juce::Colour chordOutline;
    juce::Colour playedFill;
    juce::Colour onPlayedFill;
    juce::Colour hoverCell;
    juce::Colour hoverOutline;
};

struct Palette
{
    juce::Colour background;
    juce::Colour statusBarBackground;
    juce::Colour sunken;
    juce::Colour panel;
    juce::Colour surfaceTop;
    juce::Colour surfaceBottom;
    juce::Colour bevelLight;
    juce::Colour bevelDark;
    juce::Colour raisedFillHighlight;
    juce::Colour selectedSegmentHighlight;
    juce::Colour popupShadow;
    juce::Colour rowStripe;
    juce::Colour outline;
    juce::Colour gridLine;
    juce::Colour cardOutline;
    juce::Colour popupOutline;
    juce::Colour menuSeparator;
    juce::Colour text;
    juce::Colour secondaryText;
    juce::Colour accent;
    juce::Colour focus;
    juce::Colour selectedRow;
    juce::Colour onSelectedRow;
    juce::Colour selectedRowBar;
    juce::Colour selectedRowTrack;
    juce::Colour toggleOn;
    juce::Colour onToggleOn;
    juce::Colour surfaceButton;
    juce::Colour buttonHover;
    juce::Colour buttonOn;
    juce::Colour onButtonOn;
    juce::Colour choiceOn;
    juce::Colour onChoiceOn;
    juce::Colour switchKnobOff;
    juce::Colour control;
    juce::Colour controlHover;
    juce::Colour dim;
    juce::Colour outsideNote;
    juce::Colour outsideChordFill;
    juce::Colour onOutsideChordFill;
    juce::Colour outsideChordOutline;
    juce::Colour outsidePlayedFill;
    juce::Colour onOutsidePlayedFill;
    juce::Colour outsideHoverCell;
    juce::Colour neck;
    juce::Colour fretWire;
    juce::Colour boneNut;
    juce::Colour capoBar;
    juce::Colour blockedFret;
    juce::Colour inlay;
    juce::Colour insideScaleBlock;
    juce::Colour onInsideScaleBlock;
    juce::Colour oneNoteOutsideBlock;
    juce::Colour onOneNoteOutsideBlock;
    juce::Colour outsideScaleBlock;
    juce::Colour onOutsideScaleBlock;
    juce::Colour insideScaleBlockHover;
    juce::Colour oneNoteOutsideBlockHover;
    juce::Colour outsideScaleBlockHover;
    juce::Colour outsideScaleBlockOutline;
    juce::Colour restOutline;
    juce::Colour selectionRing;
    juce::Colour pastSectionShade;
    juce::Colour pastSectionBarLine;
    juce::Colour errorRed;
    juce::Colour barError;
    juce::Colour onBarError;
    juce::Colour recordingButton;
    juce::Colour recordingOutline;
    juce::Colour closedTab;
    juce::Colour tabLine;
    juce::Colour noRoleLine;
    float numeralAlpha;
    std::array<juce::Colour, session::kSectionRoles.size()> roles;
    std::array<FretboardColours, kFretboardColourCount> fretboard;
};

const FretboardColours& fretboardColours(const Palette& palette, FretboardColour colour);

const Palette& paletteFor(ColourTheme theme);

} // namespace guitarcomposer::plugin
