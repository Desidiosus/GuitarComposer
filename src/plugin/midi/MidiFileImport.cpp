// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/MidiFileImport.h"

#include "engine/theory/Constants.h"
#include "plugin/midi/MidiClip.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <juce_audio_basics/juce_audio_basics.h>
#include <optional>

namespace guitarcomposer::plugin
{
namespace
{

constexpr std::int32_t kDrumChannel = 10;
constexpr auto kAllTracksLabel = "All tracks";

struct HeldNote
{
    double tick = 0.0;
    std::int32_t velocity = 0;
    // A note that starts at an unmatched note-off has no length unless it gets a note-off of its own.
    bool startsAtUnmatchedOff = false;
};

struct Key
{
    std::optional<HeldNote> held;
    std::optional<double> unmatchedOffTick;
};

class NotePairing
{
  public:
    explicit NotePairing(const double resolution) : ticksPerBeat_(resolution) {}

    void add(const juce::MidiMessage& message)
    {
        auto& key = keyAt(message);
        const double tick = message.getTimeStamp();
        const bool wasHeld = key.held.has_value();
        if (wasHeld && (message.isNoteOff() || !key.held->startsAtUnmatchedOff))
        {
            finish(message.getNoteNumber(), *key.held, tick);
        }
        key.held = message.isNoteOn() ? std::optional(HeldNote{.tick = tick,
                                                               .velocity = message.getVelocity(),
                                                               .startsAtUnmatchedOff = hasUnmatchedOffAt(key, tick)})
                                      : std::nullopt;
        key.unmatchedOffTick = message.isNoteOff() && !wasHeld ? std::optional(tick) : std::nullopt;
    }

    std::vector<analysis::NoteEvent> finishAt(const double lastTick)
    {
        for (std::int32_t channel = 1; channel <= kMidiChannelCount; ++channel)
        {
            for (std::int32_t note = 0; note < theory::kMidiNoteCount; ++note)
            {
                if (const auto& start = keys_[channelNoteIndex(channel, note)].held;
                    start && !start->startsAtUnmatchedOff)
                {
                    finish(note, *start, lastTick);
                }
            }
        }
        std::ranges::stable_sort(events_, {}, &analysis::NoteEvent::startBeats);
        return std::move(events_);
    }

  private:
    Key& keyAt(const juce::MidiMessage& message)
    {
        return keys_[channelNoteIndex(message.getChannel(), message.getNoteNumber())];
    }

    static bool hasUnmatchedOffAt(const Key& key, const double tick)
    {
        return key.unmatchedOffTick && juce::exactlyEqual(*key.unmatchedOffTick, tick);
    }

    void finish(const std::int32_t note, const HeldNote& start, const double endTick)
    {
        if (endTick <= start.tick)
        {
            return;
        }
        events_.push_back({.startBeats = start.tick / ticksPerBeat_,
                           .durationBeats = (endTick - start.tick) / ticksPerBeat_,
                           .note = note,
                           .velocity = start.velocity});
    }

    double ticksPerBeat_;
    std::array<Key, kChannelNoteCount> keys_{};
    std::vector<analysis::NoteEvent> events_;
};

juce::String trackName(const juce::MidiMessageSequence& sequence, const std::int32_t trackIndex)
{
    for (const auto* holder : sequence)
    {
        if (holder->message.isTrackNameEvent())
        {
            if (auto name = holder->message.getTextFromTextMetaEvent().trim(); name.isNotEmpty())
            {
                return name;
            }
        }
    }
    return "Track " + juce::String(trackIndex + 1);
}

std::vector<analysis::NoteEvent> trackEvents(const juce::MidiMessageSequence& sequence, const double ticksPerBeat)
{
    NotePairing pairing(ticksPerBeat);
    double lastTick = 0.0;
    for (const auto* holder : sequence)
    {
        const auto& message = holder->message;
        lastTick = std::max(lastTick, message.getTimeStamp());
        if (message.isNoteOnOrOff() && message.getChannel() != kDrumChannel)
        {
            pairing.add(message);
        }
    }
    return pairing.finishAt(lastTick);
}

theory::Meter meterOf(const juce::MidiFile& file, const double ticksPerBeat)
{
    juce::MidiMessageSequence signatures;
    file.findAllTimeSigEvents(signatures);

    theory::Meter meter;
    for (const auto* holder : signatures)
    {
        std::int32_t numerator = 0;
        std::int32_t denominator = 0;
        holder->message.getTimeSignatureInfo(numerator, denominator);
        if (numerator < 1 || denominator < 1)
        {
            continue;
        }
        const double start = juce::roundToInt(holder->message.getTimeStamp()) / ticksPerBeat;
        if (!meter.changes.empty() && juce::exactlyEqual(meter.changes.back().startBeats, start))
        {
            meter.changes.pop_back();
        }
        meter.changes.push_back({.startBeats = start, .numerator = numerator, .denominator = denominator});
    }
    return meter;
}

} // namespace

MidiFileResult readMidiFile(juce::InputStream& stream)
{
    juce::MidiFile file;
    if (!file.readFrom(stream, false))
    {
        return std::unexpected("Couldn't read this MIDI file.");
    }
    // Negative time formats count SMPTE frames, which have no beats to group chords on.
    if (file.getTimeFormat() <= 0)
    {
        return std::unexpected("This MIDI file keeps time in seconds, not beats, so it can't be imported.");
    }

    const double ticksPerBeat = file.getTimeFormat();
    MidiFileContents contents{.tracks = {}, .meter = meterOf(file, ticksPerBeat)};
    for (std::int32_t index = 0; index < file.getNumTracks(); ++index)
    {
        const auto& sequence = *file.getTrack(index);
        if (auto events = trackEvents(sequence, ticksPerBeat); !events.empty())
        {
            contents.tracks.push_back({.name = trackName(sequence, index), .events = std::move(events)});
        }
    }
    if (contents.tracks.empty())
    {
        return std::unexpected("This MIDI file has no notes. Drums on channel 10 are left out.");
    }
    return contents;
}

MidiFileResult readMidiFile(const juce::File& file)
{
    juce::FileInputStream stream(file);
    if (!stream.openedOk())
    {
        return std::unexpected("Couldn't open " + file.getFileName() + ".");
    }
    return readMidiFile(stream);
}

std::size_t busiestTrack(const MidiFileContents& contents)
{
    const auto busiest = std::ranges::max_element(contents.tracks, std::ranges::less{},
                                                  [](const MidiTrack& track) { return track.events.size(); });
    return static_cast<std::size_t>(busiest - contents.tracks.begin());
}

std::vector<analysis::NoteEvent> allTrackEvents(const MidiFileContents& contents)
{
    std::vector<analysis::NoteEvent> events;
    // ReSharper disable once CppUseStructuredBinding
    for (const auto& track : contents.tracks)
    {
        events.insert(events.end(), track.events.begin(), track.events.end());
    }
    std::ranges::stable_sort(events, {}, &analysis::NoteEvent::startBeats);
    return events;
}

std::vector<analysis::NoteEvent> chosenEvents(const MidiFileContents& contents, const TrackChoice track)
{
    return track ? contents.tracks.at(*track).events : allTrackEvents(contents);
}

std::vector<TrackOption> trackOptions(const MidiFileContents& contents)
{
    std::vector<TrackOption> options{{.track = std::nullopt, .label = kAllTracksLabel}};
    for (std::size_t index = 0; index < contents.tracks.size(); ++index)
    {
        options.push_back({.track = index, .label = contents.tracks[index].name});
    }
    return options;
}

std::optional<juce::File> firstMidiFile(const juce::StringArray& paths)
{
    const auto* midi = std::ranges::find_if(paths, [](const juce::String& path)
                                            { return juce::File(path).hasFileExtension(kMidiExtensions); });
    if (midi == paths.end())
    {
        return std::nullopt;
    }
    return juce::File(*midi);
}

} // namespace guitarcomposer::plugin
