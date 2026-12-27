// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/midi/MidiClip.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

namespace guitarcomposer::plugin
{

bool writeMidiFile(const juce::MidiFile& midi, const juce::File& destination);

juce::String safeFileName(const juce::String& text);
juce::String percentEncodedFileUri(const juce::File& file);
/// What to pass to JUCE's external file drag: an encoded URI on Linux and BSD, a plain path elsewhere.
juce::String externalDragName(const juce::File& file);
juce::File withMidiExtension(const juce::File& file);
juce::File dragFileFor(const MidiClip& clip);

} // namespace guitarcomposer::plugin
