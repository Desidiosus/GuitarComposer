// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/ResultActions.h"

#include "plugin/ClipExport.h"
#include "plugin/PluginProcessor.h"

namespace guitarcomposer::plugin
{
DragMidiSource::DragMidiSource(std::function<std::optional<MidiClip>()> clipProvider,
                               std::function<double()> bpmProvider)
    : provider_(std::move(clipProvider)), bpm_(std::move(bpmProvider))
{
}

void DragMidiSource::paint(juce::Graphics& g)
{
    g.setColour(dragging_ ? juce::Colours::orange : juce::Colours::darkslateblue);
    g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(1.0f), 5.0f);
    g.setColour(juce::Colours::white);
    g.drawFittedText(status_, getLocalBounds().reduced(4), juce::Justification::centred, 1);
}

void DragMidiSource::mouseDown(const juce::MouseEvent&)
{
    dragStarted_ = false;
}

void DragMidiSource::mouseDrag(const juce::MouseEvent& event)
{
    if (dragStarted_ || event.getDistanceFromDragStart() < 6)
    {
        return;
    }
    dragStarted_ = true;

    const auto clip = provider_();
    if (!clip)
    {
        return;
    }

    const auto file = dragFileFor(*clip);
    if (!writeMidiFile(toMidiFile(*clip, bpm_()), file))
    {
        showStatus("Couldn't write file");
        return;
    }
    dragFile(file);
}

void DragMidiSource::dragFile(const juce::File& file)
{
    dragging_ = true;
    showStatus("Dragging...");

    const auto started =
        juce::DragAndDropContainer::performExternalDragDropOfFiles({percentEncodedFileUri(file)}, false, this,
                                                                   [safe = SafePointer(this)]
                                                                   {
                                                                       if (safe == nullptr)
                                                                       {
                                                                           return;
                                                                       }
                                                                       safe->dragging_ = false;
                                                                       safe->showStatus("Dropped");
                                                                   });

    if (!started)
    {
        dragging_ = false;
        showStatus("Drag didn't work. Try Export instead.");
    }
}

void DragMidiSource::showStatus(const juce::String& text)
{
    status_ = text;
    repaint();
}

ResultActions::ResultActions(LabContext& labContext, std::function<std::optional<MidiClip>()> clipProvider)
    : context_(labContext), provider_(std::move(clipProvider)),
      dragSource_(provider_, [this] { return currentBpm(); })
{
    auditionButton_.onClick = [this]
    {
        if (const auto clip = provider_())
        {
            context_.audition(*clip);
        }
    };
    stopButton_.onClick = [this] { context_.processor.stopAudition(); };
    exportButton_.onClick = [this] { exportMidi(); };

    for (auto* component : std::initializer_list<juce::Component*>{&auditionButton_, &stopButton_,
                                                                   &dragSource_, &exportButton_})
    {
        addAndMakeVisible(component);
    }
}

double ResultActions::currentBpm() const
{
    const double hostBpm = context_.processor.hostBpm();
    return hostBpm > 0.0 ? hostBpm : kFallbackBpm;
}

void ResultActions::exportMidi()
{
    const auto clip = provider_();
    if (!clip)
    {
        return;
    }

    chooser_ =
        std::make_unique<juce::FileChooser>("Export MIDI",
                                            juce::File::getSpecialLocation(juce::File::userHomeDirectory)
                                                .getChildFile(safeFileName(clip->name) + ".mid"),
                                            "*.mid");

    chooser_->launchAsync(juce::FileBrowserComponent::saveMode |
                              juce::FileBrowserComponent::warnAboutOverwriting,
                          [this, clipToWrite = *clip](const juce::FileChooser& fileChooser)
                          { writeExport(clipToWrite, fileChooser.getResult()); });
}

void ResultActions::writeExport(const MidiClip& clip, const juce::File& chosen) const
{
    if (chosen == juce::File())
    {
        return;
    }
    // The Linux file chooser returns the typed name without the filter's extension.
    if (const auto destination = withMidiExtension(chosen);
        !writeMidiFile(toMidiFile(clip, currentBpm()), destination))
    {
        juce::AlertWindow::showAsync(
            juce::MessageBoxOptions::makeOptionsOk(juce::MessageBoxIconType::WarningIcon, "Export failed",
                                                   "Couldn't write " + destination.getFullPathName()),
            [](int) {});
    }
}

void ResultActions::resized()
{
    auto area = getLocalBounds();
    auditionButton_.setBounds(area.removeFromLeft(100));
    area.removeFromLeft(8);
    stopButton_.setBounds(area.removeFromLeft(70));
    area.removeFromLeft(8);
    dragSource_.setBounds(area.removeFromLeft(140));
    area.removeFromLeft(8);
    exportButton_.setBounds(area.removeFromLeft(120));
}

} // namespace guitarcomposer::plugin
