// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/MainEditor.h"

namespace guitarcomposer::plugin
{

namespace
{

constexpr int kUpkeepPerSecond = 10;

} // namespace

MainEditor::MainEditor(GuitarComposerProcessor& owner) : AudioProcessorEditor(owner), processor_(owner)
{
    applied_ = processor_.userSettings().windowSettings();
    lookAndFeel_.setTheme(applied_.theme);
    setLookAndFeel(&lookAndFeel_);

    content_.addAndMakeVisible(topBar_);
    addView(sketchView_, "Sketch", "Write a song's chords section by section.");
    addView(chordLibraryView_, "Chord library", "Mark the chord shapes you can play.");
#if GUITARCOMPOSER_LAB
    addView(labView_, "Lab", "Developer tools for trying out the engine.");
#endif
    content_.addChildComponent(statusBar_);
    statusBar_.setVisible(applied_.statusBar);
    addAndMakeVisible(content_);

    processor_.userSettings().addListener(*this);
    setResizable(true, true);
    setResizeLimits(kMinimumWindowSize.width, kMinimumWindowSize.height, kMaxWindowDimension,
                    kMaxWindowDimension);
    setSize(kMinimumWindowSize.width, kMinimumWindowSize.height);
    startTimerHz(kUpkeepPerSecond);
}

MainEditor::~MainEditor()
{
    processor_.userSettings().removeListener(*this);
    setLookAndFeel(nullptr);
}

void MainEditor::addView(Component& view, const juce::String& name, const juce::String& hintText)
{
    views_.push_back(&view);
    content_.addChildComponent(view);
    topBar_.addView(name, hintText);
}

void MainEditor::showView(const int index)
{
    for (std::size_t view = 0; view < views_.size(); ++view)
    {
        views_[view]->setVisible(static_cast<int>(view) == index);
    }
    layoutContent();
}

void MainEditor::paint(juce::Graphics& g)
{
    g.fillAll(lookAndFeel_.palette().background);
}

void MainEditor::resized()
{
    content_.setBounds(getLocalBounds());
    layoutContent();
}

void MainEditor::layoutContent()
{
    auto area = content_.getLocalBounds();
    if (statusBar_.isVisible())
    {
        statusBar_.setBounds(area.removeFromBottom(Metrics::kStatusBarHeight));
    }
    area.reduce(Metrics::kGutter, Metrics::kGutter);
    topBar_.setBounds(area.removeFromTop(Metrics::kTopBarHeight));
    area.removeFromTop(Metrics::kGutter);
    for (auto* view : views_)
    {
        if (view->isVisible())
        {
            view->setBounds(area);
        }
    }
}

void MainEditor::userSettingsChanged()
{
    const auto settings = processor_.userSettings().windowSettings();
    if (settings.theme != applied_.theme)
    {
        lookAndFeel_.setTheme(settings.theme);
        sendLookAndFeelChange();
        repaint();
    }
    applied_ = settings;
    statusBar_.setVisible(settings.statusBar);
    layoutContent();
}

void MainEditor::timerCallback()
{
    processor_.collectGarbage();
}

} // namespace guitarcomposer::plugin
