// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/NoteEvent.h"
#include "engine/theory/time/Meter.h"

#include <cstddef>
#include <expected>
#include <juce_core/juce_core.h>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

inline constexpr auto kMidiExtensions = "mid;midi";

struct MidiTrack
{
    juce::String name;
    std::vector<analysis::NoteEvent> events;
};

struct MidiFileContents
{
    std::vector<MidiTrack> tracks;
    theory::Meter meter;
};

using MidiFileResult = std::expected<MidiFileContents, juce::String>;

/// std::nullopt takes the notes of all tracks together.
using TrackChoice = std::optional<std::size_t>;

struct TrackOption
{
    TrackChoice track;
    juce::String label;
};

MidiFileResult readMidiFile(juce::InputStream& stream);
MidiFileResult readMidiFile(const juce::File& file);

std::size_t busiestTrack(const MidiFileContents& contents);
std::vector<analysis::NoteEvent> allTrackEvents(const MidiFileContents& contents);
std::vector<analysis::NoteEvent> chosenEvents(const MidiFileContents& contents, TrackChoice track);
std::vector<TrackOption> trackOptions(const MidiFileContents& contents);
std::optional<juce::File> firstMidiFile(const juce::StringArray& paths);

} // namespace guitarcomposer::plugin
