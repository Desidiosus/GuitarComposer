// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/Palette.h"

#include <array>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

const auto kDarkFretboardColours =
    std::to_array<FretboardColours>({FretboardColours{.scaleNote = juce::Colour(0xffe4c88f),
                                                      .rootNote = juce::Colour(0xfffff0cf),
                                                      .chordFill = juce::Colour(0xff4a3826),
                                                      .onChordFill = juce::Colour(0xfff0d39a),
                                                      .playedFill = juce::Colour(0xffb08a5e),
                                                      .onPlayedFill = juce::Colour(0xff21180f)},
                                     FretboardColours{.scaleNote = juce::Colour(0xff6fcfa5),
                                                      .rootNote = juce::Colour(0xffb4f5d6),
                                                      .chordFill = juce::Colour(0xff1d3a2f),
                                                      .onChordFill = juce::Colour(0xff8fe0bb),
                                                      .playedFill = juce::Colour(0xff2f7d5c),
                                                      .onPlayedFill = juce::Colour(0xffeafff5)},
                                     FretboardColours{.scaleNote = juce::Colour(0xff57a0ff),
                                                      .rootNote = juce::Colour(0xffb3d5ff),
                                                      .chordFill = juce::Colour(0xff122a52),
                                                      .onChordFill = juce::Colour(0xff7ab5ff),
                                                      .playedFill = juce::Colour(0xff2c6ae0),
                                                      .onPlayedFill = juce::Colour(0xfff2f7ff)},
                                     FretboardColours{.scaleNote = juce::Colour(0xffa99cf0),
                                                      .rootNote = juce::Colour(0xffd8d0ff),
                                                      .chordFill = juce::Colour(0xff2c2847),
                                                      .onChordFill = juce::Colour(0xffbfb4ff),
                                                      .playedFill = juce::Colour(0xff6757b4),
                                                      .onPlayedFill = juce::Colour(0xfff2efff)},
                                     FretboardColours{.scaleNote = juce::Colour(0xffe08a9e),
                                                      .rootNote = juce::Colour(0xffffc4d1),
                                                      .chordFill = juce::Colour(0xff3f2229),
                                                      .onChordFill = juce::Colour(0xfff0a5b6),
                                                      .playedFill = juce::Colour(0xffa24a60),
                                                      .onPlayedFill = juce::Colour(0xfffff0f3)}});

const auto kLightFretboardColours =
    std::to_array<FretboardColours>({FretboardColours{.scaleNote = juce::Colour(0xff5c3f10),
                                                      .rootNote = juce::Colour(0xff241405),
                                                      .chordFill = juce::Colour(0xffd5ba86),
                                                      .onChordFill = juce::Colour(0xff5c3f10),
                                                      .playedFill = juce::Colour(0xff75492a),
                                                      .onPlayedFill = juce::Colour(0xfffff8ea)},
                                     FretboardColours{.scaleNote = juce::Colour(0xff14603e),
                                                      .rootNote = juce::Colour(0xff083a24),
                                                      .chordFill = juce::Colour(0xffa9d6ba),
                                                      .onChordFill = juce::Colour(0xff14603e),
                                                      .playedFill = juce::Colour(0xff22744f),
                                                      .onPlayedFill = juce::Colour(0xffffffff)},
                                     FretboardColours{.scaleNote = juce::Colour(0xff174f9f),
                                                      .rootNote = juce::Colour(0xff0a2f6b),
                                                      .chordFill = juce::Colour(0xffaac6ea),
                                                      .onChordFill = juce::Colour(0xff174f9f),
                                                      .playedFill = juce::Colour(0xff2558b8),
                                                      .onPlayedFill = juce::Colour(0xffffffff)},
                                     FretboardColours{.scaleNote = juce::Colour(0xff4a3aa8),
                                                      .rootNote = juce::Colour(0xff2c2178),
                                                      .chordFill = juce::Colour(0xffc5bcee),
                                                      .onChordFill = juce::Colour(0xff4a3aa8),
                                                      .playedFill = juce::Colour(0xff5a4bb8),
                                                      .onPlayedFill = juce::Colour(0xffffffff)},
                                     FretboardColours{.scaleNote = juce::Colour(0xff8f2c45),
                                                      .rootNote = juce::Colour(0xff5e1428),
                                                      .chordFill = juce::Colour(0xffecb4bf),
                                                      .onChordFill = juce::Colour(0xff8f2c45),
                                                      .playedFill = juce::Colour(0xffa03c55),
                                                      .onPlayedFill = juce::Colour(0xffffffff)}});

const Palette kDarkPalette{.rosewood = juce::Colour(0xff16130f),
                           .ebony = juce::Colour(0xff0f0d0a),
                           .panel = juce::Colour(0xff241f1a),
                           .rowStripe = juce::Colour(0x0aefe6d6),
                           .outline = juce::Colour(0xff3a3229),
                           .popupOutline = juce::Colour(0xff8a7b68),
                           .bone = juce::Colour(0xffefe6d6),
                           .parchment = juce::Colour(0xffb8a990),
                           .amber = juce::Colour(0xffe8a93a),
                           .focus = juce::Colour(0xffb8a990),
                           .selectedRow = juce::Colour(0xff4a4035),
                           .onSelectedRow = juce::Colour(0xffefe6d6),
                           .toggleOn = juce::Colour(0xff8a7658),
                           .onToggleOn = juce::Colour(0xffefe6d6),
                           .choiceOn = juce::Colour(0xff806f54),
                           .onChoiceOn = juce::Colour(0xfffff8ea),
                           .switchKnobOff = juce::Colour(0xffb8a990),
                           .control = juce::Colour(0xff3a3229),
                           .controlHover = juce::Colour(0xff4a4035),
                           .dim = juce::Colour(0x8c000000),
                           .outsideNote = juce::Colour(0xff706353),
                           .fretWire = juce::Colour(0xffa49d92),
                           .boneNut = juce::Colour(0xffefe6d6),
                           .capoBar = juce::Colour(0xffa49d92),
                           .blockedFret = juce::Colour(0xff120f0c),
                           .inlay = juce::Colour(0xffd8ccb8),
                           .hoverCell = juce::Colour(0xff4a4035),
                           .cream = juce::Colour(0xffeadcbf),
                           .onCream = juce::Colour(0xff21180f),
                           .tan = juce::Colour(0xffb8965a),
                           .onTan = juce::Colour(0xff21180f),
                           .umber = juce::Colour(0xff5f5344),
                           .onUmber = juce::Colour(0xffefe6d6),
                           .selectionRing = juce::Colour(0xffe8a93a),
                           .dropTarget = juce::Colour(0xffefe6d6),
                           .pastSectionShade = juce::Colour(0xa618120c),
                           .errorRed = juce::Colour(0xfff08078),
                           .sectionPanel = juce::Colour(0xff2c261f),
                           .closedTab = juce::Colour(0xff1d1915),
                           .tabLine = juce::Colour(0xff3a3229),
                           .noRoleLine = juce::Colour(0xff5a4f42),
                           .numeralAlpha = 0.85f,
                           .roles = std::to_array<juce::Colour>(
                               {juce::Colour(0xff9b9db4), juce::Colour(0xff5cc8cf), juce::Colour(0xfff2e55a),
                                juce::Colour(0xffbb8fe0), juce::Colour(0xffa8dc6f), juce::Colour(0xfff07b3f),
                                juce::Colour(0xffe04848), juce::Colour(0xffe889c4), juce::Colour(0xff25b6ef)}),
                           .fretboard = kDarkFretboardColours};

const Palette kLightPalette{.rosewood = juce::Colour(0xffe7dcc8),
                            .ebony = juce::Colour(0xffdccfb7),
                            .panel = juce::Colour(0xfff6efe1),
                            .rowStripe = juce::Colour(0x0a241a10),
                            .outline = juce::Colour(0xffcbbb9f),
                            .popupOutline = juce::Colour(0xff8a7759),
                            .bone = juce::Colour(0xff241a10),
                            .parchment = juce::Colour(0xff5d4c38),
                            .amber = juce::Colour(0xff8f3f00),
                            .focus = juce::Colour(0xff78664a),
                            .selectedRow = juce::Colour(0xffcfb88b),
                            .onSelectedRow = juce::Colour(0xff241a10),
                            .toggleOn = juce::Colour(0xff9a8259),
                            .onToggleOn = juce::Colour(0xff241a10),
                            .choiceOn = juce::Colour(0xff7d6846),
                            .onChoiceOn = juce::Colour(0xfffff8ea),
                            .switchKnobOff = juce::Colour(0xff5d4c38),
                            .control = juce::Colour(0xffe4d7bf),
                            .controlHover = juce::Colour(0xffd6c6a8),
                            .dim = juce::Colour(0x66281a0a),
                            .outsideNote = juce::Colour(0xff877655),
                            .fretWire = juce::Colour(0xff857a68),
                            .boneNut = juce::Colour(0xff4a3826),
                            .capoBar = juce::Colour(0xff6b5f4c),
                            .blockedFret = juce::Colour(0xffd6c6a8),
                            .inlay = juce::Colour(0xff5c4a35),
                            .hoverCell = juce::Colour(0xffd6c6a8),
                            .cream = juce::Colour(0xff4b2e17),
                            .onCream = juce::Colour(0xfffff8ea),
                            .tan = juce::Colour(0xff86592f),
                            .onTan = juce::Colour(0xfffff8ea),
                            .umber = juce::Colour(0xffcdb189),
                            .onUmber = juce::Colour(0xff241a10),
                            .selectionRing = juce::Colour(0xffbc5800),
                            .dropTarget = juce::Colour(0xff241a10),
                            .pastSectionShade = juce::Colour(0x73c4b290),
                            .errorRed = juce::Colour(0xff9a1b14),
                            .sectionPanel = juce::Colour(0xfffcf7ec),
                            .closedTab = juce::Colour(0xffe0d3bb),
                            .tabLine = juce::Colour(0xffcbbb9f),
                            .noRoleLine = juce::Colour(0xff8a7759),
                            .numeralAlpha = 0.9f,
                            .roles = std::to_array<juce::Colour>(
                                {juce::Colour(0xff74685a), juce::Colour(0xff1b7f86), juce::Colour(0xff877800),
                                 juce::Colour(0xff8350b4), juce::Colour(0xff4e7f17), juce::Colour(0xffbb4f12),
                                 juce::Colour(0xffc22f2f), juce::Colour(0xffb3478b), juce::Colour(0xff0b76a8)}),
                            .fretboard = kLightFretboardColours};

} // namespace

const FretboardColours& fretboardColours(const Palette& palette, const FretboardColour colour)
{
    return palette.fretboard.at(std::to_underlying(colour));
}

const Palette& paletteFor(const ColourTheme theme)
{
    return theme == ColourTheme::Light ? kLightPalette : kDarkPalette;
}

} // namespace guitarcomposer::plugin
