// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/MainEditor.h"

#include <algorithm>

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
    applyResizeLimits(applied_.scalePercent);
    openingSize_ = fittedWindowSize(applied_.size, applied_.scalePercent, screenSize());
    setSize(openingSize_.width, openingSize_.height);
    startTimerHz(kUpkeepPerSecond);
}

MainEditor::~MainEditor()
{
    rememberSize(sizeTracker_.pending());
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
    layoutContent();
    trackSize();
}

void MainEditor::trackSize()
{
    const WindowSize size{.width = getWidth(), .height = getHeight()};
    if (resizingForSettings_ || !shown_)
    {
        sizeTracker_.resizedBySettings(size, juce::Time::getMillisecondCounter());
    }
    else
    {
        sizeTracker_.resized(size, juce::Time::getMillisecondCounter());
    }
}

void MainEditor::finishOpening()
{
    shown_ = true;
    if (WindowSize{.width = getWidth(), .height = getHeight()} == openingSize_)
    {
        resizeForSettings(fittedWindowSize(applied_.size, applied_.scalePercent, screenSize()));
    }
    sizeTracker_.expectSettling(juce::Time::getMillisecondCounter());
}

void MainEditor::resizeForSettings(const WindowSize size)
{
    const juce::ScopedValueSetter forSettings(resizingForSettings_, true);
    setSize(size.width, size.height);
}

void MainEditor::rescaleWindow(const int fromPercent, const int toPercent)
{
    const auto size = rescaledWindowSize({.width = getWidth(), .height = getHeight()}, fromPercent, toPercent,
                                         screenSize());
    applyResizeLimits(toPercent);
    resizeForSettings(size);
    rememberSize(size);
}

void MainEditor::applyResizeLimits(const int percent)
{
    const juce::ScopedValueSetter forSettings(resizingForSettings_, true);
    const auto [minWidth, minHeight] = minimumWindowSize(percent);
    setResizeLimits(minWidth, minHeight, kMaxWindowDimension, kMaxWindowDimension);
}

WindowSize MainEditor::screenSize() const
{
    const auto& displays = juce::Desktop::getInstance().getDisplays();
    const auto* display =
        isShowing() ? displays.getDisplayForRect(getScreenBounds()) : displays.getPrimaryDisplay();
    if (display == nullptr)
    {
        return kMinimumWindowSize;
    }
    const auto area = display->userBounds.toNearestIntEdges();
    return {.width = area.getWidth(), .height = area.getHeight()};
}

void MainEditor::rememberSize(const std::optional<WindowSize>& size) const
{
    if (size)
    {
        processor_.userSettings().update([saved = *size](UserSettings& settings)
                                         { settings.window.size = saved; });
    }
}

void MainEditor::layoutContent()
{
    const float scale = static_cast<float>(applied_.scalePercent) / static_cast<float>(kWholePercent);
    content_.setTransform(juce::AffineTransform::scale(scale));
    content_.setBounds(0, 0, juce::roundToInt(static_cast<float>(getWidth()) / scale),
                       juce::roundToInt(static_cast<float>(getHeight()) / scale));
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
    const int previousScale = applied_.scalePercent;
    applied_ = settings;
    statusBar_.setVisible(settings.statusBar);
    if (settings.scalePercent != previousScale)
    {
        rescaleWindow(previousScale, settings.scalePercent);
    }
    layoutContent();
}

void MainEditor::timerCallback()
{
    processor_.collectGarbage();
    if (!shown_ && isShowing())
    {
        finishOpening();
    }
    rememberSize(sizeTracker_.settled(juce::Time::getMillisecondCounter()));
}

} // namespace guitarcomposer::plugin
