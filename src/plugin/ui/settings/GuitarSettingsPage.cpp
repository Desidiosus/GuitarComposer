// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/settings/GuitarSettingsPage.h"

#include "plugin/ui/Theme.h"

#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

ValueChoice<FretboardColour, SwatchMenu>::Entry colourEntry(const FretboardColour colour, const juce::String& name)
{
    return {.value = colour,
            .option = {.label = name,
                       .swatch = [colour](const juce::Component& component)
                       { return fretboardColours(paletteOf(component), colour).playedFill; },
                       .separatorAfter = false}};
}

std::vector<ValueChoice<FretboardColour, SwatchMenu>::Entry> fretboardColourEntries()
{
    return {colourEntry(FretboardColour::Gold, "Muted gold"), colourEntry(FretboardColour::Mint, "Mint green"),
            colourEntry(FretboardColour::Blue, "Blue"), colourEntry(FretboardColour::Violet, "Violet"),
            colourEntry(FretboardColour::Rose, "Rose")};
}

} // namespace

GuitarSettingsPage::GuitarSettingsPage(SharedUserSettings& settings)
    : SettingsPage(settings), fretboardColour_(fretboardColourEntries())
{
    addGroup("Hand");
    addRow("Left-handed", leftHanded_, "Flip fretboard and chord diagrams for a left-handed guitar.",
           [](auto& stored) -> auto& { return stored.leftHanded; });
    addRow("Highest fret", highestFret_, "Shapes never go above this fret.",
           [](auto& stored) -> auto& { return stored.hand.highestFret; });
    addRow("Frets on the neck", neckFrets_, "How many frets the fretboard shows.",
           [](auto& stored) -> auto& { return stored.fretboard.frets; });
    addRow("Fret spacing", fretSpacing_, "How fret widths shrink up the neck, like a real guitar or all the same.",
           [](auto& stored) -> auto& { return stored.fretboard.spacing; });
    addRow("Capo shown as", capoLook_, "Show the capo as the nut, or as a bar on the full neck.",
           [](auto& stored) -> auto& { return stored.fretboard.capo; });
    addRow("Fretboard colour", fretboardColour_, "The colour of scale and chord notes on the fretboard.",
           [](auto& stored) -> auto& { return stored.fretboard.colour; });
    addGroup("Shapes");
    addRow("Shape style", shapeStyle_, "Prefer open chords, barre chords, or either.",
           [](auto& stored) -> auto& { return stored.hand.preferences.style; });
    addRow("Fret region", fretRegion_, "Prefer shapes between these frets.",
           [](auto& stored) -> auto& { return stored.hand.preferences.region; });
    addRow("Difficulty", difficulty_, "Which shape difficulties to suggest.",
           [](auto& stored) -> auto& { return stored.hand.preferences.difficulties; });
    addRow("Partial shapes", partialShapes_, "Allow shapes that sound on only three strings.",
           [](auto& stored) -> auto& { return stored.hand.preferences.partialShapes; });
}

} // namespace guitarcomposer::plugin
