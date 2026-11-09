// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/SketchView.h"

#include "plugin/EmbeddedData.h"
#include "plugin/midi/MidiClip.h"
#include "plugin/state/InstrumentState.h"

#include <optional>

namespace guitarcomposer::plugin
{

namespace
{

struct SketchSettings
{
    HandSettings hand;
    FretboardSettings fretboard;
    bool leftHanded = false;
    ChordNameSettings chordNames;
};

} // namespace

SketchView::SketchView(GuitarComposerProcessor& processor)
    : processor_(processor),
      fretboard_(embeddedTunings(),
                 {.tuningChosen = [this](const guitar::Tuning& tuning) { processor_.setTuning(tuning); },
                  .capoChosen = [this](const std::int32_t capo) { processor_.setCapo(capo); },
                  .noteClicked = [this](const FretClick& click)
                  { processor_.audition(MidiClip{.name = {}, .chords = {{click.midi}}}); }})
{
    addAndMakeVisible(fretboard_);
    processor_.addChangeListener(this);
    refresh();
}

SketchView::~SketchView()
{
    processor_.removeChangeListener(this);
}

void SketchView::changeListenerCallback(juce::ChangeBroadcaster*)
{
    refresh();
}

// ReSharper disable CppUseStructuredBinding
void SketchView::refresh()
{
    const auto settings = processor_.userSettings().read(
        [](const UserSettings& stored)
        {
            return SketchSettings{.hand = stored.hand,
                                  .fretboard = stored.fretboard,
                                  .leftHanded = stored.leftHanded,
                                  .chordNames = stored.chordNames};
        });
    const auto profile = processor_.profileWith(settings.hand);
    const auto& look = settings.fretboard;
    fretboard_.setModel({.tuning = profile.tuning,
                         .neck = {.capo = profile.capo,
                                  .highestFret = look.frets,
                                  .spacing = look.spacing,
                                  .capoLook = look.capo,
                                  .leftHanded = settings.leftHanded},
                         .highestCapo = highestCapoBelow(profile.highestFret),
                         .scale = std::nullopt,
                         .chord = {},
                         .display = displayOptionsOf(settings.chordNames)});
    resized();
}
// ReSharper restore CppUseStructuredBinding

void SketchView::resized()
{
    fretboard_.setBounds(getLocalBounds().removeFromTop(fretboard_.preferredHeight()));
}

} // namespace guitarcomposer::plugin
