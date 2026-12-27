// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/ClipExport.h"

#include "plugin/Utf8Text.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::plugin;

TEST_CASE("dragged file names avoid characters hosts mishandle", "[clipexport]")
{
    CHECK(safeFileName("Cmaj7") == "Cmaj7");
    CHECK(safeFileName("C maj7 / E") == "C-maj7-E");
    CHECK(safeFileName("F#m7b5") == "Fsm7b5");
    CHECK(safeFileName(textOf("E♭△7")) == "Eb-7");
    CHECK(safeFileName("   ") == "clip");
    CHECK(safeFileName("--a--b--") == "a-b");
}

TEST_CASE("file URIs are percent-encoded for hosts that require it", "[clipexport]")
{
    CHECK(percentEncodedFileUri(juce::File("/tmp/Guitar Composer/C maj.mid")) ==
          "file:///tmp/Guitar%20Composer/C%20maj.mid");
}

TEST_CASE("dragged files are named the way the platform's drag needs", "[clipexport]")
{
    const auto file = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("C maj.mid");
#if JUCE_LINUX || JUCE_BSD
    CHECK(externalDragName(file) == percentEncodedFileUri(file));
#else
    CHECK(externalDragName(file) == file.getFullPathName());
#endif
}

TEST_CASE("exported files always get a MIDI extension", "[clipexport]")
{
    CHECK(withMidiExtension(juce::File("/tmp/song")).getFileName() == "song.mid");
    CHECK(withMidiExtension(juce::File("/tmp/song.mid")).getFileName() == "song.mid");
    CHECK(withMidiExtension(juce::File("/tmp/song.midi")).getFileName() == "song.midi");
}

TEST_CASE("MIDI files are written into folders that don't exist yet", "[clipexport]")
{
    const juce::TemporaryFile folder;
    const auto destination = folder.getFile().getChildFile("nested").getChildFile("clip.mid");
    CHECK(writeMidiFile(toMidiFile(MidiClip{"C", {{60, 64, 67}}, 2.0}, 120.0), destination));
    CHECK(destination.existsAsFile());
    CHECK(folder.getFile().deleteRecursively());
}
