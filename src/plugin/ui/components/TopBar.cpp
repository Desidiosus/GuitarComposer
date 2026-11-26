// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/TopBar.h"

#include "BinaryData.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kHistoryButtonCount = 2;
constexpr auto kPanicLabel = "Stop all notes";
constexpr auto kPreviewSoundLabel = "Preview sound";

Hint historyHint(const juce::String& label, const juce::String& verb, const std::optional<std::string>& stepName)
{
    if (!stepName)
    {
        return {.label = label, .text = "Nothing to " + label.toLowerCase() + "."};
    }
    return {.label = label, .text = verb + ": " + juce::String(*stepName) + "."};
}

enum class Edge : std::uint8_t
{
    Left,
    Right
};

void placeIconButton(juce::Rectangle<std::int32_t>& area, juce::Component& button, const Edge edge = Edge::Left)
{
    const auto take = [&](const std::int32_t width)
    { return edge == Edge::Left ? area.removeFromLeft(width) : area.removeFromRight(width); };
    button.setBounds(take(area.getHeight()).reduced(0, Metrics::kGap / 2));
    take(Metrics::kGap);
}

} // namespace

void TopBar::ViewTabs::currentTabChanged(const std::int32_t index, const juce::String&)
{
    onChosen_(index);
}

TopBar::TopBar(Callbacks callbacks)
    : settings_("Settings", iconPath(BinaryData::settings_svg, BinaryData::settings_svgSize), kToolbarButtonStyle),
      tabs_(std::move(callbacks.viewChosen)),
      undo_("Undo", iconPath(BinaryData::undo_svg, BinaryData::undo_svgSize), kToolbarButtonStyle),
      redo_("Redo", iconPath(BinaryData::redo_svg, BinaryData::redo_svgSize), kToolbarButtonStyle),
      soundOnIcon_(iconPath(BinaryData::volume_up_svg, BinaryData::volume_up_svgSize)),
      soundOffIcon_(iconPath(BinaryData::volume_off_svg, BinaryData::volume_off_svgSize)),
      previewSound_(kPreviewSoundLabel, soundOnIcon_, kToolbarButtonStyle),
      panic_(kPanicLabel, iconPath(BinaryData::priority_high_svg, BinaryData::priority_high_svgSize),
             kToolbarButtonStyle)
{
    settings_.onClick = std::move(callbacks.settings);
    undo_.onClick = std::move(callbacks.undo);
    redo_.onClick = std::move(callbacks.redo);
    previewSound_.onClick = [this, changed = std::move(callbacks.previewSoundChanged)]
    {
        showPreviewSound(!previewSoundOn_);
        changed(previewSoundOn_);
    };
    panic_.onClick = std::move(callbacks.panic);
    setHint(settings_, {.label = "Settings", .text = "Window size, colours, chord names and your guitar."});
    setHint(panic_, {.label = kPanicLabel, .text = "Stops playback and silences every note, stuck ones too."});
    showHistory({});
    showPreviewSound(previewSoundOn_);
    addAndMakeVisible(settings_);
    addAndMakeVisible(tabs_);
    addAndMakeVisible(undo_);
    addAndMakeVisible(redo_);
    addAndMakeVisible(previewSound_);
    addAndMakeVisible(panic_);
}

void TopBar::showHistory(const sketch::StepNames& names)
{
    undo_.setEnabled(names.undo.has_value());
    redo_.setEnabled(names.redo.has_value());
    setHint(undo_, historyHint("Undo", "Take back", names.undo));
    setHint(redo_, historyHint("Redo", "Do again", names.redo));
}

void TopBar::showHistoryButtons(const bool shown)
{
    undo_.setVisible(shown);
    redo_.setVisible(shown);
}

void TopBar::showPreviewSound(const bool on)
{
    previewSoundOn_ = on;
    previewSound_.setIcon(on ? soundOnIcon_ : soundOffIcon_);
    setHint(previewSound_, {.label = kPreviewSoundLabel,
                            .text = on ? "Mute the plugin's own sound. Your DAW instrument still plays."
                                       : "Play the plugin's own sound again."});
}

std::int32_t TopBar::tabsRight() const
{
    const auto tabCount = tabs_.getNumTabs();
    if (tabCount == 0)
    {
        return tabs_.getX();
    }
    return std::min(tabs_.getX() + tabs_.getTabButton(tabCount - 1)->getRight(), tabs_.getRight());
}

void TopBar::addView(const juce::String& name, const juce::String& hintText)
{
    tabs_.addTab(name, juce::Colours::transparentBlack, -1);
    setHint(*tabs_.getTabButton(tabs_.getNumTabs() - 1), {.label = name, .text = hintText});
}

void TopBar::paint(juce::Graphics& g)
{
    fillPanel(g, *this, getLocalBounds().toFloat());
}

void TopBar::resized()
{
    auto area = getLocalBounds().reduced(Metrics::kGap, Metrics::kGap / 2);
    placeIconButton(area, settings_);
    placeIconButton(area, panic_, Edge::Right);
    placeIconButton(area, previewSound_, Edge::Right);
    const std::int32_t historyLength = kHistoryButtonCount * (area.getHeight() + Metrics::kGap);
    tabs_.setBounds(area.removeFromLeft(std::max(0, area.getWidth() - historyLength)));
    area.setLeft(tabsRight() + Metrics::kGap);
    placeIconButton(area, undo_);
    placeIconButton(area, redo_);
}

void TopBar::lookAndFeelChanged()
{
    tabs_.resized();
    resized();
}

} // namespace guitarcomposer::plugin
