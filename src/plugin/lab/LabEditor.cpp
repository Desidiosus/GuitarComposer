// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/LabEditor.h"

#include "plugin/lab/NotesTab.h"

namespace guitarcomposer::plugin
{
namespace
{

// Reaper does not process a new CLAP or LV2 instance until its transport has played once.
constexpr juce::uint32 kHostSilenceTimeoutMs = 1000;

} // namespace

LabEditor::LabEditor(GuitarComposerProcessor& owner)
    : AudioProcessorEditor(owner), processor_(owner),
      context_{.processor = owner, .audition = [this](const MidiClip& clip) { auditionRequested(clip); }}
{
    header_.setText("GuitarComposer lab  |  " + processor_.formatName() + "  |  " +
                        juce::String(juce::PluginHostType().getHostDescription()),
                    juce::dontSendNotification);

    previewToggle_.setToggleState(processor_.previewSoundEnabled(), juce::dontSendNotification);
    previewToggle_.onClick = [this] { processor_.setPreviewSoundEnabled(previewToggle_.getToggleState()); };
    panicButton_.onClick = [this] { processor_.panic(); };

    hostNotice_.setText("Your DAW hasn't started this plugin yet. Press play and stop once to wake it up.",
                        juce::dontSendNotification);
    hostNotice_.setColour(juce::Label::backgroundColourId, juce::Colours::darkred);
    hostNotice_.setVisible(false);

    const auto tabColour = getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId);
    tabs_.addTab("Notes", tabColour, new NotesTab(context_), true);

    for (auto* component :
         std::initializer_list<Component*>{&header_, &previewToggle_, &panicButton_, &hostNotice_, &tabs_})
    {
        addAndMakeVisible(component);
    }
    hostNotice_.setVisible(false);

    processor_.addChangeListener(this);
    setResizable(true, true);
    setResizeLimits(640, 420, 2400, 1600);
    setSize(900, 600);
    startTimerHz(10);
}

LabEditor::~LabEditor()
{
    processor_.removeChangeListener(this);
}

void LabEditor::paint(juce::Graphics& g)
{
    g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
}

void LabEditor::resized()
{
    auto area = getLocalBounds().reduced(8);
    auto top = area.removeFromTop(28);
    panicButton_.setBounds(top.removeFromRight(70));
    top.removeFromRight(8);
    previewToggle_.setBounds(top.removeFromRight(130));
    header_.setBounds(top);

    if (hostNotice_.isVisible())
    {
        area.removeFromTop(4);
        hostNotice_.setBounds(area.removeFromTop(24));
    }
    area.removeFromTop(4);
    tabs_.setBounds(area);
}

void LabEditor::auditionRequested(const MidiClip& clip)
{
    pendingAudition_ = PendingAudition{.processCallsAtRequest = processor_.processCallCount(),
                                       .requestedAtMs = juce::Time::getMillisecondCounter()};
    processor_.audition(clip);
}

void LabEditor::timerCallback()
{
    processor_.collectGarbage();

    if (!pendingAudition_)
    {
        return;
    }

    if (processor_.processCallCount() != pendingAudition_->processCallsAtRequest)
    {
        pendingAudition_.reset();
        if (hostNotice_.isVisible())
        {
            hostNotice_.setVisible(false);
            resized();
        }
        return;
    }

    if (juce::Time::getMillisecondCounter() - pendingAudition_->requestedAtMs > kHostSilenceTimeoutMs &&
        !hostNotice_.isVisible())
    {
        hostNotice_.setVisible(true);
        resized();
    }
}

void LabEditor::changeListenerCallback(juce::ChangeBroadcaster*)
{
    previewToggle_.setToggleState(processor_.previewSoundEnabled(), juce::dontSendNotification);
    refreshTabs();
}

void LabEditor::refreshTabs() const
{
    for (int index = 0; index < tabs_.getNumTabs(); ++index)
    {
        if (auto* tab = dynamic_cast<LabTab*>(tabs_.getTabContentComponent(index)))
        {
            tab->refresh();
        }
    }
}

} // namespace guitarcomposer::plugin
