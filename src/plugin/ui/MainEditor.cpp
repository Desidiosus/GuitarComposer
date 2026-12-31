// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/MainEditor.h"

#include "plugin/ui/ComponentLayout.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kHousekeepingIntervalMs = 100;

WindowSize sizeOf(const juce::Rectangle<float> area)
{
    const auto whole = area.toNearestIntEdges();
    return {.width = whole.getWidth(), .height = whole.getHeight()};
}

bool runsStandalone(const juce::AudioProcessor& processor)
{
    return processor.wrapperType == juce::AudioProcessor::wrapperType_Standalone;
}

} // namespace

MainEditor::MainEditor(GuitarComposerProcessor& owner) : AudioProcessorEditor(owner), processor_(owner)
{
    applied_ = processor_.userSettings().windowSettings();
    lookAndFeel_.setLook(applied_);

    addAndMakeVisible(topBar_);
    addView(chordsView_, "Chords", "Write a song's chords section by section.");
    addView(chordLibraryView_, "Chord library", "Mark the chord shapes you can play.");
#if GUITARCOMPOSER_LAB
    addView(labView_, "Lab", "Developer tools for trying out the engine.");
#endif
    addChildComponent(settingsPopup_);
    addChildComponent(statusBar_);
    statusBar_.setVisible(applied_.statusBar);
    setLookAndFeel(&lookAndFeel_);

    processor_.userSettings().addListener(*this);
    processor_.addChangeListener(this);
    refreshTopBar();
    setWantsKeyboardFocus(true);
    setResizable(true, true);
    applyMinimumSize();
    openingSize_ = fittedSize(applied_.size);
    setSize(openingSize_.width, openingSize_.height);
    startTimer(kHousekeepingIntervalMs);
}

MainEditor::~MainEditor()
{
    rememberSize(sizeTracker_.pending());
    processor_.removeChangeListener(this);
    processor_.userSettings().removeListener(*this);
    setLookAndFeel(nullptr);
}

void MainEditor::changeListenerCallback(juce::ChangeBroadcaster*)
{
    refreshTopBar();
}

void MainEditor::refreshTopBar()
{
    refreshHistory();
    topBar_.setPreviewSoundEnabled(processor_.store().read(playbackSettingsIn).previewSound);
    refreshTransport();
}

void MainEditor::refreshTransport()
{
    topBar_.setTransport(processor_.store().read(playbackSettingsIn).followHost, processor_.playback().tempo(),
                         processor_.playback().timeSignature());
}

void MainEditor::changePlaybackSettings(const std::function<void(PlaybackSettings&)>& change)
{
    processor_.store().changeSettings([&change](ProjectSettings& settings) { change(settings.playbackSettings); });
}

void MainEditor::askToStartNewSession()
{
    confirm_.show(
        *this,
        {.message = "Start a new session? Everything starts over, tuning and tempo included. You can't undo this.",
         .action = "New session"},
        [this] { processor_.startNewSession(); });
}

void MainEditor::refreshHistory()
{
    topBar_.setStepNames(
        processor_.store().read([](const ProjectState& project) { return project.history.stepNames(); }));
}

bool MainEditor::keyPressed(const juce::KeyPress& key)
{
    if (!chordsView_.isVisible())
    {
        return false;
    }
    const auto modifiers = key.getModifiers();
    const bool command = modifiers.isCommandDown() && !modifiers.isAltDown();
    const auto keyCode = juce::CharacterFunctions::toUpperCase(static_cast<juce::juce_wchar>(key.getKeyCode()));
    if (command && keyCode == 'Z')
    {
        modifiers.isShiftDown() ? chordsView_.redo() : chordsView_.undo();
        return true;
    }
    if (command && !modifiers.isShiftDown() && keyCode == 'Y')
    {
        chordsView_.redo();
        return true;
    }
    return false;
}

void MainEditor::addView(Component& view, const juce::String& name, const juce::String& hintText)
{
    views_.push_back({.component = &view, .focus = nullptr});
    addChildComponent(view);
    topBar_.addView(name, hintText);
}

void MainEditor::setCurrentView(const std::int32_t index)
{
    for (std::size_t view = 0; view < views_.size(); ++view)
    {
        auto& [component, focus] = views_[view];
        if (component->isVisible())
        {
            focus = component->hasKeyboardFocus(true) ? getCurrentlyFocusedComponent() : nullptr;
        }
        component->setVisible(static_cast<std::int32_t>(view) == index);
    }
    topBar_.setHistoryButtonsVisible(chordsView_.isVisible());
    layoutContent();
    const auto& selected = views_[static_cast<std::size_t>(index)];
    const bool focusFellToEditor = getCurrentlyFocusedComponent() == nullptr || hasKeyboardFocus(false);
    if (focusFellToEditor)
    {
        restoreFocus(selected.focus);
    }
}

void MainEditor::paint(juce::Graphics& g)
{
    g.fillAll(lookAndFeel_.palette().background);
}

void MainEditor::resized()
{
    layoutContent();
    trackSize();
    settingsPopup_.windowResized();
}

void MainEditor::trackSize()
{
    const auto size = currentSize();
    if (resizingForSettings_ || !opened_)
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
    opened_ = true;
    if (runsStandalone(processor_) && currentSize() == openingSize_)
    {
        resizeForSettings(fittedSize(applied_.size));
    }
    sizeTracker_.expectSettling(juce::Time::getMillisecondCounter());
}

void MainEditor::resizeForSettings(const WindowSize size)
{
    const juce::ScopedValueSetter forSettings(resizingForSettings_, true);
    setSize(size.width, size.height);
}

void MainEditor::applyMinimumSize()
{
    const juce::ScopedValueSetter forSettings(resizingForSettings_, true);
    const auto minimum = minimumSize();
    setResizeLimits(minimum.width, minimum.height, kMaxWindowDimension, kMaxWindowDimension);
    updateNativeLimits();
}

void MainEditor::updateNativeLimits() const
{
    if (auto* peer = getPeer(); peer != nullptr && !peer->isFullScreen())
    {
        peer->updateBounds();
    }
}

WindowControls MainEditor::windowControls()
{
    return {.onSizeChange = [this](const WindowSize size) { chooseWindowSize(size); },
            .displaySize = [this] { return displaySize(); },
            .minimumSize = [this] { return minimumSize(); },
            .currentSize = [this] { return currentSize(); }};
}

void MainEditor::chooseWindowSize(const WindowSize size)
{
    const auto fitted = fittedSize(size);
    resizeForSettings(fitted);
    rememberSize(fitted);
}

WindowSize MainEditor::currentSize() const
{
    return {.width = getWidth(), .height = getHeight()};
}

WindowSize MainEditor::displayAreaSize(juce::Rectangle<float> juce::Displays::Display::* area) const
{
    const auto& displays = juce::Desktop::getInstance().getDisplays();
    const auto* display = isShowing() ? displays.getDisplayForRect(getScreenBounds()) : displays.getPrimaryDisplay();
    return display == nullptr ? minimumSize() : sizeOf(display->*area);
}

WindowSize MainEditor::screenSize() const
{
    return displayAreaSize(&juce::Displays::Display::userBounds);
}

WindowSize MainEditor::displaySize() const
{
    return displayAreaSize(&juce::Displays::Display::logicalBounds);
}

WindowSize MainEditor::minimumSize() const
{
    return minimumWindowSize(processor_.userSettings().windowSettings().fontPercent);
}

WindowSize MainEditor::fittedSize(const WindowSize wanted) const
{
    return fittedWindowSize(wanted, minimumSize(), screenSize());
}

void MainEditor::rememberSize(const std::optional<WindowSize>& size) const
{
    if (size)
    {
        processor_.userSettings().update([saved = *size](UserSettings& settings) { settings.window.size = saved; });
    }
}

void MainEditor::layoutContent()
{
    auto area = getLocalBounds();
    if (statusBar_.isVisible())
    {
        statusBar_.setBounds(area.removeFromBottom(scaledToFont(*this, Metrics::kStatusBarHeight)));
    }
    settingsPopup_.setBounds(area);
    area.removeFromTop(Metrics::kGap);
    topBar_.setBounds(area.removeFromTop(scaledToFont(*this, Metrics::kTopBarHeight)).reduced(Metrics::kGutter, 0));
    area.removeFromTop(Metrics::kGap);
    for (const auto& view : views_)
    {
        if (view.component->isVisible())
        {
            view.component->setBounds(area);
        }
    }
}

void MainEditor::userSettingsChanged()
{
    const auto settings = processor_.userSettings().windowSettings();
    const bool fontChanged = settings.fontPercent != applied_.fontPercent;
    if (fontChanged || settings.theme != applied_.theme)
    {
        lookAndFeel_.setLook(settings);
        sendLookAndFeelChange();
        layOutWithChildren(*this);
    }
    applied_ = settings;
    statusBar_.setVisible(settings.statusBar);
    layoutContent();
    if (fontChanged)
    {
        applyMinimumSize();
    }
}

void MainEditor::timerCallback()
{
    if (!opened_ && isShowing())
    {
        finishOpening();
    }
    rememberSize(sizeTracker_.settled(juce::Time::getMillisecondCounter()));
    refreshTransport();
}

} // namespace guitarcomposer::plugin
