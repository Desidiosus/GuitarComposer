// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/SectionTimeline.h"

#include "plugin/midi/MidiClip.h"
#include "plugin/midi/SectionClip.h"

namespace guitarcomposer::plugin
{
namespace
{

template <typename Includes> NoteSet notesOfChords(const SectionTimeline& timeline, Includes&& includes)
{
    NoteSet notes;
    for (const auto& chord : timeline.chords)
    {
        if (includes(chord))
        {
            notes |= chord.notes;
        }
    }
    return notes;
}

} // namespace

NoteSet noteSetOf(const std::span<const std::int32_t> midiNotes)
{
    NoteSet notes;
    for (const std::int32_t note : midiNotes)
    {
        notes.set(static_cast<std::size_t>(note));
    }
    return notes;
}

SectionTimeline sectionTimeline(const session::Section& section, const theory::Meter& songMeter)
{
    const auto clip = sectionClip(section, songMeter);
    SectionTimeline timeline{.lengthBeats = clip.lengthBeats};
    for (const auto& [notes, timing] : timedChords(clip))
    {
        timeline.chords.push_back({.startBeats = timing.startBeats,
                                   .endBeats = timing.startBeats + timing.lengthBeats,
                                   .notes = noteSetOf(notes)});
    }
    return timeline;
}

NoteSet notesSpanning(const SectionTimeline& timeline, const double beat)
{
    return notesOfChords(timeline,
                         [beat](const PlayedChord& chord) { return chord.startBeats < beat && beat < chord.endBeats; });
}

NoteSet notesAt(const SectionTimeline& timeline, const double beat)
{
    return notesOfChords(timeline, [beat](const PlayedChord& chord)
                         { return chord.startBeats <= beat && beat < chord.endBeats; });
}

} // namespace guitarcomposer::plugin
