// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/LabEditor.h"

#include "plugin/EmbeddedData.h"
#include "plugin/lab/ChordTab.h"
#include "plugin/lab/DetectTab.h"
#include "plugin/lab/NameNotesTab.h"
#include "plugin/lab/NotesTab.h"
#include "plugin/lab/RomanTab.h"
#include "plugin/lab/ScaleFinderTab.h"
#include "plugin/lab/ScaleTab.h"
#include "plugin/lab/ShapesTab.h"
#include "plugin/lab/TransformTab.h"

#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

// Reaper does not process a new CLAP or LV2 instance until its transport has played once.
constexpr juce::uint32 kHostSilenceTimeoutMs = 1000;

} // namespace

LabEditor::LabEditor(GuitarComposerProcessor& owner)
    : AudioProcessorEditor(owner), processor_(owner),
      context_{.processor = owner,
               .audition = [this](const MidiClip& clip) { auditionRequested(clip); },
               .worker = worker_},
      labSettingsBar_([this](const theory::DisplayOptions& before, const theory::DisplayOptions& after)
                      { processor_.setDisplayOptions(before, after); }),
      labInstrumentBar_(
          embeddedTunings(),
          {.tuningChanged = [this](const guitar::Tuning& tuning) { processor_.setTuning(tuning); },
           .capoChanged = [this](const int capo) { processor_.setCapo(capo); },
           .handChanged = [this](const HandSettings& before, const HandSettings& after)
           { processor_.setHand(before, after); },
           .leftHandedChanged =
               [this](const bool leftHanded)
           {
               processor_.setLeftHanded(leftHanded);
               tabs_.repaint();
           }})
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

    analysisSettings_ = currentAnalysisSettings();
    labSettingsBar_.setOptions(analysisSettings_.display);
    labInstrumentBar_.setProfile(analysisSettings_.setup.profile);
    labInstrumentBar_.setLeftHanded(processor_.leftHanded());

    const auto tabColour = getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId);
    tabs_.addTab("Notes", tabColour, new NotesTab(context_), true);
    tabs_.addTab("Chord", tabColour, new ChordTab(context_), true);
    tabs_.addTab("Name notes", tabColour, new NameNotesTab(context_), true);
    tabs_.addTab("Scale", tabColour, new ScaleTab(context_), true);
    tabs_.addTab("Scale finder", tabColour, new ScaleFinderTab(context_), true);
    tabs_.addTab("Roman", tabColour, new RomanTab(context_), true);
    tabs_.addTab("Shapes", tabColour, new ShapesTab(context_), true);
    tabs_.addTab("Transform", tabColour, new TransformTab(context_), true);
    tabs_.addTab("Detect", tabColour, new DetectTab(context_), true);

    for (auto* component :
         std::initializer_list<Component*>{&header_, &previewToggle_, &panicButton_, &labSettingsBar_,
                                           &labInstrumentBar_, &hostNotice_, &tabs_})
    {
        addAndMakeVisible(component);
    }
    hostNotice_.setVisible(false);

    processor_.addChangeListener(this);
    setResizable(true, true);
    setResizeLimits(920, 680, 2400, 1600);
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
    labSettingsBar_.setBounds(area.removeFromTop(26));
    area.removeFromTop(4);
    labInstrumentBar_.setBounds(area.removeFromTop(LabInstrumentBar::preferredHeight()));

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
    auto latest = currentAnalysisSettings();
    previewToggle_.setToggleState(processor_.previewSoundEnabled(), juce::dontSendNotification);
    labSettingsBar_.setOptions(latest.display);
    labInstrumentBar_.setProfile(latest.setup.profile);
    labInstrumentBar_.setLeftHanded(processor_.leftHanded());
    refreshTabsIfChanged(std::move(latest));
    tabs_.repaint();
}

LabEditor::AnalysisSettings LabEditor::currentAnalysisSettings() const
{
    return {.display = processor_.displayOptions(), .setup = processor_.guitarSetup()};
}

void LabEditor::refreshTabsIfChanged(AnalysisSettings latest)
{
    if (latest == analysisSettings_)
    {
        return;
    }
    analysisSettings_ = std::move(latest);
    refreshTabs();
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
