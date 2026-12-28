// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/ClipExport.h"

#include "plugin/midi/MidiFileImport.h"

namespace guitarcomposer::plugin
{
namespace
{

bool isSafeCharacter(const juce::juce_wchar c)
{
    return c < 128 && (juce::CharacterFunctions::isLetterOrDigit(c) || c == '_');
}

juce::juce_wchar withAsciiAccidental(const juce::juce_wchar c)
{
    if (constexpr juce::juce_wchar kUnicodeSharp = 0x266F; c == '#' || c == kUnicodeSharp)
    {
        return 's';
    }
    if (constexpr juce::juce_wchar kUnicodeFlat = 0x266D; c == kUnicodeFlat)
    {
        return 'b';
    }
    return c;
}

} // namespace

bool writeMidiFile(const juce::MidiFile& midi, const juce::File& destination)
{
    if (destination.getParentDirectory().createDirectory().failed() || !destination.deleteFile())
    {
        return false;
    }
    juce::FileOutputStream out(destination);
    return out.openedOk() && midi.writeTo(out, 1);
}

juce::String safeFileName(const juce::String& text)
{
    juce::String result;
    bool pendingDash = false;
    for (auto pointer = text.getCharPointer(); !pointer.isEmpty();)
    {
        const auto c = withAsciiAccidental(pointer.getAndAdvance());
        if (!isSafeCharacter(c))
        {
            pendingDash = true;
            continue;
        }
        if (pendingDash && result.isNotEmpty())
        {
            result << '-';
        }
        pendingDash = false;
        result << juce::String::charToString(c);
    }
    return result.isEmpty() ? juce::String("clip") : result;
}

juce::String percentEncodedFileUri(const juce::File& file)
{
    juce::StringArray segments;
    segments.addTokens(file.getFullPathName(), "/", {});
    for (auto& segment : segments)
    {
        segment = juce::URL::addEscapeChars(segment, false);
    }
    return "file://" + segments.joinIntoString("/");
}

juce::String externalDragName(const juce::File& file)
{
#if JUCE_LINUX || JUCE_BSD
    return percentEncodedFileUri(file);
#else
    return file.getFullPathName();
#endif
}

juce::File withMidiExtension(const juce::File& file)
{
    return file.hasFileExtension(kMidiExtensions) ? file : file.withFileExtension("mid");
}

juce::File dragFileFor(const MidiClip& clip)
{
    return juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("GuitarComposer")
        .getChildFile(safeFileName(clip.name) + ".mid");
}

} // namespace guitarcomposer::plugin
