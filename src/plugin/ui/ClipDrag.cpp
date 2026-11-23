// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/ClipDrag.h"

#include "plugin/midi/ClipExport.h"

#include <utility>

namespace guitarcomposer::plugin
{

void dragClipOut(const MidiClip& clip, const double bpm, juce::Component& source,
                 std::function<void(ClipDragEvent)> onEvent)
{
    const auto file = dragFileFor(clip);
    if (!writeMidiFile(toMidiFile(clip, bpm), file))
    {
        onEvent(ClipDragEvent::WriteFailed);
        return;
    }

    onEvent(ClipDragEvent::Started);
    const auto finished = [safeSource = juce::Component::SafePointer(&source), onEvent]
    {
        if (safeSource != nullptr)
        {
            onEvent(ClipDragEvent::Finished);
        }
    };
    if (!juce::DragAndDropContainer::performExternalDragDropOfFiles({percentEncodedFileUri(file)}, false, &source,
                                                                    finished))
    {
        onEvent(ClipDragEvent::NotStarted);
    }
}

} // namespace guitarcomposer::plugin
