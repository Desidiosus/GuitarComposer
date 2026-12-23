// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/MidiClip.h"

#include "engine/theory/Constants.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <span>

namespace guitarcomposer::plugin
{
namespace
{

constexpr std::int32_t kTicksPerQuarter = 960;
constexpr double kMicrosecondsPerMinute = 60'000'000.0;
constexpr std::int32_t kTrackNameMetaEvent = 3;

std::vector<ChordTiming> evenTimings(const MidiClip& clip)
{
    std::vector<ChordTiming> timings;
    for (std::size_t index = 0; index < clip.chords.size(); ++index)
    {
        timings.push_back(
            {.startBeats = static_cast<double>(index) * clip.beatsPerChord, .lengthBeats = clip.beatsPerChord});
    }
    return timings;
}

double endBeat(const std::span<const TimedChord> chords)
{
    double end = 0.0;
    for (const auto& [notes, timing] : chords)
    {
        end = std::max(end, timing.startBeats + timing.lengthBeats);
    }
    return end;
}

void addTimeSignature(juce::MidiMessageSequence& track, const theory::TimeSignature& signature)
{
    track.addEvent(juce::MidiMessage::timeSignatureMetaEvent(signature.numerator, signature.denominator),
                   signature.startBeats * kTicksPerQuarter);
}

void addTimeSignatures(juce::MidiMessageSequence& track, const theory::Meter& meter)
{
    const auto start = theory::signatureAt(meter, 0.0);
    addTimeSignature(track, start);
    for (const auto& change : meter.changes)
    {
        if (change != start)
        {
            addTimeSignature(track, change);
        }
    }
}

} // namespace

std::vector<std::int32_t> playableNotes(const std::vector<std::int32_t>& notes)
{
    std::vector<std::int32_t> playable;
    for (const std::int32_t note : notes)
    {
        if (const std::int32_t valid = std::clamp(note, theory::kLowestMidiNote, theory::kHighestMidiNote);
            !std::ranges::contains(playable, valid))
        {
            playable.push_back(valid);
        }
    }
    return playable;
}

std::vector<TimedChord> timedChords(const MidiClip& clip)
{
    jassert(clip.timings.empty() || clip.timings.size() == clip.chords.size());
    const auto even = clip.timings.empty() ? evenTimings(clip) : std::vector<ChordTiming>{};
    const auto& timings = clip.timings.empty() ? even : clip.timings;
    std::vector<TimedChord> chords;
    for (const auto& [notes, timing] : std::views::zip(clip.chords, timings))
    {
        if (timing.lengthBeats > 0.0)
        {
            chords.push_back({.notes = playableNotes(notes), .timing = timing});
        }
    }
    return chords;
}

std::vector<TimedMidiEvent> noteEvents(const std::span<const TimedChord> chords)
{
    std::vector<TimedMidiEvent> events;
    for (const auto& [notes, timing] : chords)
    {
        for (const std::int32_t note : notes)
        {
            events.push_back(
                {.beat = timing.startBeats, .message = juce::MidiMessage::noteOn(kClipChannel, note, kClipVelocity)});
            events.push_back({.beat = timing.startBeats + timing.lengthBeats,
                              .message = juce::MidiMessage::noteOff(kClipChannel, note)});
        }
    }
    return events;
}

juce::MidiFile toMidiFile(const MidiClip& clip, const double bpm)
{
    juce::MidiMessageSequence track;
    track.addEvent(juce::MidiMessage::textMetaEvent(kTrackNameMetaEvent, clip.name), 0);
    track.addEvent(juce::MidiMessage::tempoMetaEvent(juce::roundToInt(kMicrosecondsPerMinute / bpm)), 0);
    addTimeSignatures(track, clip.meter);

    const auto chords = timedChords(clip);
    for (const auto& [beat, message] : noteEvents(chords))
    {
        track.addEvent(message, beat * kTicksPerQuarter);
    }

    track.addEvent(juce::MidiMessage::endOfTrack(), std::max(endBeat(chords), clip.lengthBeats) * kTicksPerQuarter);
    track.updateMatchedPairs();

    juce::MidiFile file;
    file.setTicksPerQuarterNote(kTicksPerQuarter);
    file.addTrack(track);
    return file;
}

} // namespace guitarcomposer::plugin
