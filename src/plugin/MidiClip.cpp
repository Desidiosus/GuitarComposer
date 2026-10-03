// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/MidiClip.h"

#include "engine/theory/Constants.h"

#include <algorithm>

namespace guitarcomposer::plugin
{
namespace
{

constexpr int kTicksPerQuarter = 960;
constexpr double kMicrosecondsPerMinute = 60'000'000.0;
constexpr int kTrackNameMetaEvent = 3;

} // namespace

std::vector<int> playableNotes(const std::vector<int>& notes)
{
    std::vector<int> playable;
    for (const int note : notes)
    {
        if (const int valid = std::clamp(note, theory::kLowestMidiNote, theory::kHighestMidiNote);
            !std::ranges::contains(playable, valid))
        {
            playable.push_back(valid);
        }
    }
    return playable;
}

juce::MidiFile toMidiFile(const MidiClip& clip, const double bpm)
{
    juce::MidiMessageSequence track;
    track.addEvent(juce::MidiMessage::textMetaEvent(kTrackNameMetaEvent, clip.name), 0);
    track.addEvent(juce::MidiMessage::tempoMetaEvent(juce::roundToInt(kMicrosecondsPerMinute / bpm)), 0);
    track.addEvent(juce::MidiMessage::timeSignatureMetaEvent(4, 4), 0);

    for (std::size_t index = 0; index < clip.chords.size(); ++index)
    {
        const double on = static_cast<double>(index) * clip.beatsPerChord * kTicksPerQuarter;
        const double off = on + clip.beatsPerChord * kTicksPerQuarter;
        for (const int note : playableNotes(clip.chords[index]))
        {
            track.addEvent(juce::MidiMessage::noteOn(kClipChannel, note, kClipVelocity), on);
            track.addEvent(juce::MidiMessage::noteOff(kClipChannel, note), off);
        }
    }

    const double end = static_cast<double>(clip.chords.size()) * clip.beatsPerChord * kTicksPerQuarter;
    track.addEvent(juce::MidiMessage::endOfTrack(), end);
    track.updateMatchedPairs();

    juce::MidiFile file;
    file.setTicksPerQuarterNote(kTicksPerQuarter);
    file.addTrack(track);
    return file;
}

} // namespace guitarcomposer::plugin
