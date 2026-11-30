// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/Palette.h"

#include <array>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

const auto kDarkFretboardColours =
    std::to_array<FretboardColours>({FretboardColours{.scaleText = juce::Colour(0xffd9b46a),
                                                      .rootText = juce::Colour(0xffffe2a6),
                                                      .chordFill = juce::Colour(0xff3a3020),
                                                      .onChordFill = juce::Colour(0xffe6c27d),
                                                      .playedFill = juce::Colour(0xff8f6d2e),
                                                      .onPlayedFill = juce::Colour(0xfffff4dd)},
                                     FretboardColours{.scaleText = juce::Colour(0xff6fcfa5),
                                                      .rootText = juce::Colour(0xffb4f5d6),
                                                      .chordFill = juce::Colour(0xff1d3a2f),
                                                      .onChordFill = juce::Colour(0xff8fe0bb),
                                                      .playedFill = juce::Colour(0xff2f7d5c),
                                                      .onPlayedFill = juce::Colour(0xffeafff5)},
                                     FretboardColours{.scaleText = juce::Colour(0xff57a0ff),
                                                      .rootText = juce::Colour(0xffb3d5ff),
                                                      .chordFill = juce::Colour(0xff122a52),
                                                      .onChordFill = juce::Colour(0xff7ab5ff),
                                                      .playedFill = juce::Colour(0xff2c6ae0),
                                                      .onPlayedFill = juce::Colour(0xfff2f7ff)},
                                     FretboardColours{.scaleText = juce::Colour(0xffa99cf0),
                                                      .rootText = juce::Colour(0xffd8d0ff),
                                                      .chordFill = juce::Colour(0xff2c2847),
                                                      .onChordFill = juce::Colour(0xffbfb4ff),
                                                      .playedFill = juce::Colour(0xff5f52a8),
                                                      .onPlayedFill = juce::Colour(0xfff2efff)},
                                     FretboardColours{.scaleText = juce::Colour(0xffe08a9e),
                                                      .rootText = juce::Colour(0xffffc4d1),
                                                      .chordFill = juce::Colour(0xff3f2229),
                                                      .onChordFill = juce::Colour(0xfff0a5b6),
                                                      .playedFill = juce::Colour(0xff9a4458),
                                                      .onPlayedFill = juce::Colour(0xfffff0f3)}});

const auto kLightFretboardColours =
    std::to_array<FretboardColours>({FretboardColours{.scaleText = juce::Colour(0xff8a6514),
                                                      .rootText = juce::Colour(0xff5c4205),
                                                      .chordFill = juce::Colour(0xfff1e3c4),
                                                      .onChordFill = juce::Colour(0xff6e5112),
                                                      .playedFill = juce::Colour(0xffb8892f),
                                                      .onPlayedFill = juce::Colour(0xffffffff)},
                                     FretboardColours{.scaleText = juce::Colour(0xff1f8a5b),
                                                      .rootText = juce::Colour(0xff0d5c3a),
                                                      .chordFill = juce::Colour(0xffd3efe2),
                                                      .onChordFill = juce::Colour(0xff1b6e49),
                                                      .playedFill = juce::Colour(0xff2f9d6e),
                                                      .onPlayedFill = juce::Colour(0xffffffff)},
                                     FretboardColours{.scaleText = juce::Colour(0xff1f66d1),
                                                      .rootText = juce::Colour(0xff0d3f8f),
                                                      .chordFill = juce::Colour(0xffd7e6fd),
                                                      .onChordFill = juce::Colour(0xff1a56b0),
                                                      .playedFill = juce::Colour(0xff2c6ae0),
                                                      .onPlayedFill = juce::Colour(0xffffffff)},
                                     FretboardColours{.scaleText = juce::Colour(0xff5b4bc4),
                                                      .rootText = juce::Colour(0xff3a2d8f),
                                                      .chordFill = juce::Colour(0xffe3dffb),
                                                      .onChordFill = juce::Colour(0xff4b3db0),
                                                      .playedFill = juce::Colour(0xff6a5bd0),
                                                      .onPlayedFill = juce::Colour(0xffffffff)},
                                     FretboardColours{.scaleText = juce::Colour(0xffb8435d),
                                                      .rootText = juce::Colour(0xff7f2338),
                                                      .chordFill = juce::Colour(0xfff7dbe2),
                                                      .onChordFill = juce::Colour(0xff9c3550),
                                                      .playedFill = juce::Colour(0xffc2566f),
                                                      .onPlayedFill = juce::Colour(0xffffffff)}});

const Palette kDarkPalette{.background = juce::Colour(0xff1e2126),
                           .panel = juce::Colour(0xff15171b),
                           .raised = juce::Colour(0xff2a2e35),
                           .rowStripe = juce::Colour(0xff30353d),
                           .outline = juce::Colour(0xff3a404a),
                           .popupOutline = juce::Colour(0xff9a9996),
                           .text = juce::Colour(0xffd8dde3),
                           .dimText = juce::Colour(0xff8a94a3),
                           .accent = juce::Colour(0xffe0a33a),
                           .focus = juce::Colour(0xff7d8796),
                           .selection = juce::Colour(0xff4b7bd1),
                           .onSelection = juce::Colours::white,
                           .control = juce::Colour(0xff3a404a),
                           .controlHover = juce::Colour(0xff4a525e),
                           .dim = juce::Colours::black.withAlpha(0.55f),
                           .scaleNote = juce::Colour(0xff2f5a46),
                           .scaleRoot = juce::Colour(0xff3fa36f),
                           .onScaleRoot = juce::Colour(0xff08150e),
                           .outsideNote = juce::Colour(0xff454c57),
                           .fretWire = juce::Colour(0xff6b5a45),
                           .nut = juce::Colour(0xffdddddd),
                           .capoBar = juce::Colour(0xff8b929c),
                           .blockedFret = juce::Colour(0xff17191d),
                           .inlay = juce::Colour(0xff5d6672),
                           .hoverCell = juce::Colour(0xff3a404a),
                           .onHoverCell = juce::Colour(0xffe3e7ec),
                           .known = juce::Colour(0xff9bd17f),
                           .inScaleChord = juce::Colour(0xff4b7bd1),
                           .onInScaleChord = juce::Colours::white,
                           .oneNoteOutsideChord = juce::Colour(0xff5f7391),
                           .outsideScaleChord = juce::Colour(0xff4d545f),
                           .onChordCard = juce::Colours::white,
                           .selectedOutline = juce::Colours::white,
                           .pastSectionShade = juce::Colour(0xa614161a),
                           .error = juce::Colour(0xffd9534f),
                           .sectionPanel = juce::Colour(0xff343a44),
                           .closedTab = juce::Colour(0xff24282e),
                           .selectedTab = juce::Colour(0xff2c3a4e),
                           .tabLine = juce::Colour(0xff4a515c),
                           .noRoleLine = juce::Colour(0xff5d6672),
                           .fretboard = kDarkFretboardColours};

const Palette kLightPalette{.background = juce::Colour(0xfff4f5f7),
                            .panel = juce::Colour(0xffe6e8ec),
                            .raised = juce::Colour(0xffffffff),
                            .rowStripe = juce::Colour(0xfff1f3f6),
                            .outline = juce::Colour(0xffc4c9d1),
                            .popupOutline = juce::Colour(0xff8b929c),
                            .text = juce::Colour(0xff1f2329),
                            .dimText = juce::Colour(0xff5d6672),
                            .accent = juce::Colour(0xffc7841a),
                            .focus = juce::Colour(0xff8c95a2),
                            .selection = juce::Colour(0xff3b6cc4),
                            .onSelection = juce::Colours::white,
                            .control = juce::Colour(0xffd5d9df),
                            .controlHover = juce::Colour(0xffc4c9d1),
                            .dim = juce::Colours::black.withAlpha(0.35f),
                            .scaleNote = juce::Colour(0xffcfe9da),
                            .scaleRoot = juce::Colour(0xff3fa36f),
                            .onScaleRoot = juce::Colour(0xff08150e),
                            .outsideNote = juce::Colour(0xffb8bec7),
                            .fretWire = juce::Colour(0xffb89f80),
                            .nut = juce::Colour(0xff8a8f98),
                            .capoBar = juce::Colour(0xff6b7280),
                            .blockedFret = juce::Colour(0xffd5d9df),
                            .inlay = juce::Colour(0xffa3abb6),
                            .hoverCell = juce::Colour(0xffd5d9df),
                            .onHoverCell = juce::Colour(0xff1f2329),
                            .known = juce::Colour(0xff3f8f4a),
                            .inScaleChord = juce::Colour(0xff3b6cc4),
                            .onInScaleChord = juce::Colours::white,
                            .oneNoteOutsideChord = juce::Colour(0xffa8bad3),
                            .outsideScaleChord = juce::Colour(0xffc9ced6),
                            .onChordCard = juce::Colour(0xff1f2329),
                            .selectedOutline = juce::Colour(0xff1f2329),
                            .pastSectionShade = juce::Colour(0x80c4c9d1),
                            .error = juce::Colour(0xffc9302c),
                            .sectionPanel = juce::Colour(0xffffffff),
                            .closedTab = juce::Colour(0xffdfe2e7),
                            .selectedTab = juce::Colour(0xffe3edf9),
                            .tabLine = juce::Colour(0xffc4c9d1),
                            .noRoleLine = juce::Colour(0xffa3abb6),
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
