// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/SectionClip.h"

#include "engine/progression/Unroll.h"
#include "plugin/Utf8Text.h"

namespace guitarcomposer::plugin
{

MidiClip sectionClip(const session::Section& section, const theory::Meter& songMeter)
{
    const auto unrolled = progression::unrollSection(section, songMeter);
    MidiClip clip{.name = textOf(section.name),
                  .chords = {},
                  .timings = {},
                  .meter = unrolled.meter,
                  .lengthBeats = unrolled.lengthBeats};
    for (const auto& timed : unrolled.chords)
    {
        clip.chords.push_back(timed.chord.midiNotes);
        clip.timings.push_back({.startBeats = timed.startBeats, .lengthBeats = timed.lengthBeats});
    }
    return clip;
}

} // namespace guitarcomposer::plugin
