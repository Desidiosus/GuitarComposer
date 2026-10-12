// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/LabEditor.h"

#include "plugin/lab/ChordTab.h"
#include "plugin/lab/NameNotesTab.h"
#include "plugin/lab/NotesTab.h"
#include "plugin/lab/RomanTab.h"
#include "plugin/lab/ScaleTab.h"
#include "plugin/lab/ShapesTab.h"

namespace guitarcomposer::plugin
{
namespace
{

// Reaper does not process a new CLAP or LV2 instance until its transport has played once.
constexpr juce::uint32 kHostSilenceTimeoutMs = 1000;

juce::String loadErrorText(const theory::LoadError& error)
{
    return juce::String(error.document) + " " + juce::String(error.path) + ": " + juce::String(error.message);
}

} // namespace

LabEditor::LabEditor(GuitarComposerProcessor& owner)
    : AudioProcessorEditor(owner), processor_(owner),
      context_{.processor = owner,
               .audition = [this](const MidiClip& clip) { auditionRequested(clip); },
               .worker = worker_},
      preferences_(
          [this](const theory::DisplayOptions& options)
          {
              processor_.setDisplayOptions(options);
              refreshTabs();
          }),
      instrumentBar_(
          GuitarComposerProcessor::tunings(),
          [this](const guitar::Profile& profile) { processor_.setProfile(profile); },
          [this](const bool leftHanded) { leftHandedChanged(leftHanded); })
{
    header_.setText("GuitarComposer lab  |  " + processor_.formatName() + "  |  " +
                        juce::String(juce::PluginHostType().getHostDescription()),
                    juce::dontSendNotification);

    previewToggle_.setToggleState(processor_.previewSoundEnabled(), juce::dontSendNotification);
    previewToggle_.onClick = [this] { processor_.setPreviewSoundEnabled(previewToggle_.getToggleState()); };
    panicButton_.onClick = [this] { processor_.panic(); };
    preferences_.setOptions(processor_.displayOptions());

    hostNotice_.setText("Your DAW hasn't started this plugin yet. Press play and stop once to wake it up.",
                        juce::dontSendNotification);
    hostNotice_.setColour(juce::Label::backgroundColourId, juce::Colours::darkred);

    const auto& loaded = GuitarComposerProcessor::catalogue();
    if (!loaded)
    {
        catalogueNotice_.setText("Chord catalogue failed to load: " + loadErrorText(loaded.error()),
                                 juce::dontSendNotification);
    }
    catalogueNotice_.setColour(juce::Label::backgroundColourId, juce::Colours::darkred);
    instrumentBar_.setProfile(processor_.profile());
    instrumentBar_.setLeftHanded(processor_.leftHanded());

    const auto* guitarError = GuitarComposerProcessor::guitarDataError();
    if (guitarError != nullptr)
    {
        guitarNotice_.setText("Guitar data failed to load: " + loadErrorText(*guitarError),
                              juce::dontSendNotification);
    }
    guitarNotice_.setColour(juce::Label::backgroundColourId, juce::Colours::darkred);

    const auto tabColour = getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId);
    tabs_.addTab("Notes", tabColour, new NotesTab(context_), true);
    tabs_.addTab("Chord", tabColour, new ChordTab(context_), true);
    tabs_.addTab("Name notes", tabColour, new NameNotesTab(context_), true);
    tabs_.addTab("Scale", tabColour, new ScaleTab(context_), true);
    tabs_.addTab("Roman", tabColour, new RomanTab(context_), true);
    tabs_.addTab("Shapes", tabColour, new ShapesTab(context_), true);

    for (auto* component : std::initializer_list<Component*>{&header_, &previewToggle_, &panicButton_,
                                                             &preferences_, &instrumentBar_, &hostNotice_,
                                                             &catalogueNotice_, &guitarNotice_, &tabs_})
    {
        addAndMakeVisible(component);
    }
    hostNotice_.setVisible(false);
    catalogueNotice_.setVisible(!loaded.has_value());
    guitarNotice_.setVisible(guitarError != nullptr);

    processor_.addChangeListener(this);
    setResizable(true, true);
    setResizeLimits(900, 680, 2400, 1600);
    setSize(1100, 760);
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

    area.removeFromTop(4);
    preferences_.setBounds(area.removeFromTop(26));
    area.removeFromTop(4);
    instrumentBar_.setBounds(area.removeFromTop(26));

    for (auto* notice : {&hostNotice_, &catalogueNotice_, &guitarNotice_})
    {
        if (notice->isVisible())
        {
            area.removeFromTop(4);
            notice->setBounds(area.removeFromTop(24));
        }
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
        showHostNotice(false);
        return;
    }

    if (juce::Time::getMillisecondCounter() - pendingAudition_->requestedAtMs > kHostSilenceTimeoutMs)
    {
        showHostNotice(true);
    }
}

void LabEditor::showHostNotice(const bool visible)
{
    if (hostNotice_.isVisible() == visible)
    {
        return;
    }
    hostNotice_.setVisible(visible);
    resized();
}

void LabEditor::changeListenerCallback(juce::ChangeBroadcaster*)
{
    previewToggle_.setToggleState(processor_.previewSoundEnabled(), juce::dontSendNotification);
    preferences_.setOptions(processor_.displayOptions());
    instrumentBar_.setProfile(processor_.profile());
    instrumentBar_.setLeftHanded(processor_.leftHanded());
    refreshTabs();
}

void LabEditor::leftHandedChanged(const bool leftHanded)
{
    processor_.setLeftHanded(leftHanded);
    tabs_.repaint();
}

void LabEditor::refreshTabs() const
{
    for (int index = 0; index < tabs_.getNumTabs(); ++index)
    {
        if (auto* tab = dynamic_cast<LabTab*>(tabs_.getTabContentComponent(index)))
        {
            tab->refreshWhenVisible();
        }
    }
}

} // namespace guitarcomposer::plugin
