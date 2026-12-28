// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/TopBar.h"

#include "BinaryData.h"
#include "plugin/Utf8Text.h"
#include "plugin/audio/TransportText.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kHistoryButtonCount = 2;
constexpr auto kMenuLabel = "Menu";
constexpr auto kPanicLabel = "Stop all notes";
constexpr auto kPreviewSoundLabel = "Preview sound";
constexpr auto kFollowHostLabel = "Follow host";
constexpr auto kTempoLabel = "Tempo";
constexpr auto kSignatureLabel = "Time signature";
constexpr auto kSignatureRule = "a time signature such as 3/4 or 6/8.";

juce::String withLowercaseStart(const juce::String& text)
{
    return text.substring(0, 1).toLowerCase() + text.substring(1);
}

Hint historyHint(const juce::String& label, const std::optional<std::string>& stepName)
{
    if (!stepName)
    {
        return {.label = label, .text = "Nothing to " + label.toLowerCase() + "."};
    }
    return {.label = label, .text = label + " " + withLowercaseStart(*stepName) + "."};
}

enum class Edge : std::uint8_t
{
    Left,
    Right
};

void placeControl(juce::Rectangle<std::int32_t>& area, juce::Component& control, const std::int32_t width,
                  const std::int32_t gapAfter, const Edge edge)
{
    const auto removeFromEdge = [&](const std::int32_t length)
    { return edge == Edge::Left ? area.removeFromLeft(length) : area.removeFromRight(length); };
    control.setBounds(
        removeFromEdge(width).withSizeKeepingCentre(width, scaledToFont(control, Metrics::kControlHeight)));
    removeFromEdge(gapAfter);
}

void placeIconButton(juce::Rectangle<std::int32_t>& area, juce::Component& button, const Edge edge = Edge::Left)
{
    placeControl(area, button, scaledToFont(button, Metrics::kTopBarButtonWidth), Metrics::kGap, edge);
}

template <typename Value, typename OnChange>
TypedField::Callbacks fieldCallbacks(std::optional<Value> (*parse)(std::string_view), OnChange onChange,
                                     const juce::String& problem)
{
    return {.problem = [parse, problem](const juce::String& text)
            { return parse(text.toStdString()) ? std::nullopt : std::optional(problem); },
            .onCommit =
                [parse, onChange = std::move(onChange)](const juce::String& text)
            {
                if (const auto value = parse(text.toStdString()))
                {
                    onChange(*value);
                }
            }};
}

juce::String tempoRule()
{
    return "a tempo from " + juce::String(tempoText(kMinInternalBpm)) + " to " + tempoText(kMaxInternalBpm) + " " +
           textOf(kTempoUnit) + ".";
}

} // namespace

void TopBar::ViewTabs::currentTabChanged(const std::int32_t index, const juce::String&)
{
    onChange_(index);
}

TopBar::TopBar(Callbacks callbacks)
    : menu_(kMenuLabel, iconPath(BinaryData::menu_svg, BinaryData::menu_svgSize), kIconButtonStyle),
      tabs_(std::move(callbacks.onViewChange)),
      undo_("Undo", iconPath(BinaryData::undo_svg, BinaryData::undo_svgSize), kIconButtonStyle),
      redo_("Redo", iconPath(BinaryData::redo_svg, BinaryData::redo_svgSize), kIconButtonStyle),
      soundOnIcon_(iconPath(BinaryData::volume_up_svg, BinaryData::volume_up_svgSize)),
      soundOffIcon_(iconPath(BinaryData::volume_off_svg, BinaryData::volume_off_svgSize)),
      previewSound_(kPreviewSoundLabel, soundOnIcon_, kIconButtonStyle),
      panic_(kPanicLabel, exclamationMarkIcon(), kIconButtonStyle),
      followOnIcon_(iconPath(BinaryData::sync_svg, BinaryData::sync_svgSize)),
      followOffIcon_(iconPath(BinaryData::sync_disabled_svg, BinaryData::sync_disabled_svgSize)),
      followHost_(kFollowHostLabel, followOnIcon_, kIconButtonStyle),
      tempo_(fieldCallbacks(parseTempo, std::move(callbacks.onTempoChange), "Type " + tempoRule())),
      tempoUnit_({}, textOf(kTempoUnit)),
      signature_(fieldCallbacks(parseTimeSignature, std::move(callbacks.onSignatureChange),
                                juce::String("Type ") + kSignatureRule))
{
    menu_.onClick =
        [this, onNewSession = std::move(callbacks.onNewSession), onSettingsClick = std::move(callbacks.onSettingsClick)]
    {
        auto menu = themedMenu(*this);
        menu.addItem("New session", onNewSession);
        menu.addItem("Settings", onSettingsClick);
        showButtonMenu(menu_, std::move(menu));
    };
    undo_.onClick = std::move(callbacks.onUndo);
    redo_.onClick = std::move(callbacks.onRedo);
    previewSound_.onClick = [this, onChange = std::move(callbacks.onPreviewSoundChange)]
    {
        setPreviewSoundEnabled(!previewSoundOn_);
        onChange(previewSoundOn_);
    };
    panic_.onClick = std::move(callbacks.onPanic);
    followHost_.onClick = [this, onChange = std::move(callbacks.onFollowHostChange)]
    {
        setFollowHost(!followHostOn_);
        onChange(followHostOn_);
    };
    setHint(menu_, {.label = kMenuLabel, .text = "Start a new session or open the settings."});
    setHint(panic_, {.label = kPanicLabel, .text = "Stops playback and silences every note, stuck ones too."});
    setStepNames({});
    setPreviewSoundEnabled(previewSoundOn_);
    addAndMakeVisible(menu_);
    addAndMakeVisible(tabs_);
    addAndMakeVisible(undo_);
    addAndMakeVisible(redo_);
    addAndMakeVisible(previewSound_);
    addAndMakeVisible(panic_);
    addAndMakeVisible(followHost_);
    addAndMakeVisible(tempo_);
    tempoUnit_.setBorderSize({});
    addAndMakeVisible(tempoUnit_);
    addAndMakeVisible(signature_);
    setFollowHost(followHostOn_);
    setMouseClickGrabsKeyboardFocus(false);
    for (auto* button : {&menu_, &undo_, &redo_, &previewSound_, &panic_, &followHost_})
    {
        disableClickFocus(*button, TabStop::Keep);
    }
}

void TopBar::setStepNames(const session::StepNames& names)
{
    undo_.setEnabled(names.undo.has_value());
    redo_.setEnabled(names.redo.has_value());
    setHint(undo_, historyHint("Undo", names.undo));
    setHint(redo_, historyHint("Redo", names.redo));
}

void TopBar::setHistoryButtonsVisible(const bool visible)
{
    undo_.setVisible(visible);
    redo_.setVisible(visible);
}

void TopBar::setPreviewSoundEnabled(const bool on)
{
    previewSoundOn_ = on;
    previewSound_.setIcon(on ? soundOnIcon_ : soundOffIcon_);
    setHint(previewSound_, {.label = kPreviewSoundLabel,
                            .text = on ? "Mute the plugin's own sound. Your DAW instrument still plays."
                                       : "Play the plugin's own sound again."});
}

void TopBar::setTransport(const bool followHost, const double bpm, const theory::TimeSignature& signature)
{
    if (followHost != followHostOn_)
    {
        setFollowHost(followHost);
    }
    tempo_.setTextUnlessTyping(tempoText(bpm));
    signature_.setTextUnlessTyping(signatureText(signature));
}

void TopBar::setFollowHost(const bool on)
{
    followHostOn_ = on;
    followHost_.setIcon(on ? followOnIcon_ : followOffIcon_);
    setHint(followHost_,
            {.label = kFollowHostLabel,
             .text = on ? "Playing with your DAW's tempo and time signature. Click to use the plugin's own."
                        : "Playing on the plugin's own tempo and time signature. Click to follow your DAW again."});
    tempo_.setEnabled(!on);
    signature_.setEnabled(!on);
    setHint(tempo_, {.label = kTempoLabel,
                     .text = on ? juce::String("Your DAW's tempo. Turn off Follow host to type your own.")
                                : "Double-click to type " + tempoRule()});
    setHint(signature_, {.label = kSignatureLabel,
                         .text = on ? juce::String("Your DAW's time signature. Turn off Follow host to type your own.")
                                    : juce::String("Double-click to type ") + kSignatureRule});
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

void TopBar::resized()
{
    auto area = getLocalBounds().reduced(Metrics::kTopBarInset, Metrics::kGap / 2);
    placeIconButton(area, menu_);
    placeIconButton(area, panic_, Edge::Right);
    placeIconButton(area, previewSound_, Edge::Right);
    const std::int32_t fieldWidth = scaledToFont(*this, Metrics::kTransportFieldWidth);
    const std::int32_t unitWidth = textWidth(textFont(*this), tempoUnit_.getText()) + 2 * Metrics::kGap;
    placeControl(area, signature_, fieldWidth, Metrics::kGap, Edge::Right);
    placeControl(area, tempoUnit_, unitWidth, Metrics::kGap / 2, Edge::Right);
    placeControl(area, tempo_, fieldWidth, Metrics::kGap, Edge::Right);
    placeIconButton(area, followHost_, Edge::Right);
    const std::int32_t historyLength =
        kHistoryButtonCount * (scaledToFont(*this, Metrics::kTopBarButtonWidth) + Metrics::kGap);
    tabs_.setBounds(area.removeFromLeft(std::max(0, area.getWidth() - historyLength)));
    area.setLeft(tabsRight() + Metrics::kGap);
    placeIconButton(area, undo_);
    placeIconButton(area, redo_);
}

void TopBar::lookAndFeelChanged()
{
    tempoUnit_.setFont(textFont(*this));
    tempoUnit_.setColour(juce::Label::textColourId, paletteOf(*this).secondaryText);
    tabs_.resized();
    resized();
}

} // namespace guitarcomposer::plugin
