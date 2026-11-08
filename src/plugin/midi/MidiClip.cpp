// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/MidiClip.h"

#include "engine/theory/Constants.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <ranges>

namespace guitarcomposer::plugin
{
namespace
{

constexpr std::int32_t kTicksPerQuarter = 960;
constexpr double kMicrosecondsPerMinute = 60'000'000.0;
constexpr std::int32_t kTrackNameMetaEvent = 3;

std::vector<ClipSpan> evenSpans(const MidiClip& clip)
{
    std::vector<ClipSpan> spans;
    for (std::size_t index = 0; index < clip.chords.size(); ++index)
    {
        spans.push_back(
            {.startBeats = static_cast<double>(index) * clip.beatsPerChord, .lengthBeats = clip.beatsPerChord});
    }
    return spans;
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
    jassert(clip.spans.empty() || clip.spans.size() == clip.chords.size());
    const auto even = clip.spans.empty() ? evenSpans(clip) : std::vector<ClipSpan>{};
    const auto& spans = clip.spans.empty() ? even : clip.spans;
    std::vector<TimedChord> chords;
    for (const auto& [notes, span] : std::views::zip(clip.chords, spans))
    {
        if (span.lengthBeats > 0.0)
        {
            chords.push_back({.notes = playableNotes(notes), .span = span});
        }
    }
    return chords;
}

juce::MidiFile toMidiFile(const MidiClip& clip, const double bpm)
{
    juce::MidiMessageSequence track;
    track.addEvent(juce::MidiMessage::textMetaEvent(kTrackNameMetaEvent, clip.name), 0);
    track.addEvent(juce::MidiMessage::tempoMetaEvent(juce::roundToInt(kMicrosecondsPerMinute / bpm)), 0);
    track.addEvent(juce::MidiMessage::timeSignatureMetaEvent(4, 4), 0);

    double end = 0.0;
    for (const auto& [notes, span] : timedChords(clip))
    {
        const double on = span.startBeats * kTicksPerQuarter;
        const double off = on + span.lengthBeats * kTicksPerQuarter;
        for (const std::int32_t note : notes)
        {
            track.addEvent(juce::MidiMessage::noteOn(kClipChannel, note, kClipVelocity), on);
            track.addEvent(juce::MidiMessage::noteOff(kClipChannel, note), off);
        }
        end = std::max(end, off);
    }

    track.addEvent(juce::MidiMessage::endOfTrack(), end);
    track.updateMatchedPairs();

    juce::MidiFile file;
    file.setTicksPerQuarterNote(kTicksPerQuarter);
    file.addTrack(track);
    return file;
}

} // namespace guitarcomposer::plugin
