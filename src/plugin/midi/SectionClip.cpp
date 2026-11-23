// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/SectionClip.h"

#include "engine/sketch/Unroll.h"
#include "plugin/Utf8Text.h"

namespace guitarcomposer::plugin
{

MidiClip sectionClip(const sketch::Section& section, const analysis::Meter& songMeter)
{
    const auto unrolled = sketch::unrollSection(section, songMeter);
    MidiClip clip{.name = textOf(section.name),
                  .chords = {},
                  .spans = {},
                  .meter = unrolled.meter,
                  .lengthBeats = unrolled.lengthBeats};
    for (const auto& timed : unrolled.chords)
    {
        clip.chords.push_back(timed.chord.midiNotes);
        clip.spans.push_back({.startBeats = timed.startBeats, .lengthBeats = timed.lengthBeats});
    }
    return clip;
}

} // namespace guitarcomposer::plugin
