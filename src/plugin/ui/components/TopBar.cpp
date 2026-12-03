// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/TopBar.h"

#include "BinaryData.h"
#include "plugin/Utf8Text.h"
#include "plugin/audio/InternalTransport.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

#include <algorithm>
#include <cstdint>
#include <format>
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
constexpr auto kWidestSignature = "12/16";
constexpr auto kTempoLabel = "Tempo";
constexpr auto kSignatureLabel = "Time signature";
constexpr auto kSignatureRule = "a time signature such as 3/4 or 6/8.";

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

void placeControl(juce::Rectangle<std::int32_t>& area, juce::Component& control, const std::int32_t width,
                  const std::int32_t gapAfter, const Edge edge)
{
    const auto take = [&](const std::int32_t length)
    { return edge == Edge::Left ? area.removeFromLeft(length) : area.removeFromRight(length); };
    control.setBounds(take(width).withSizeKeepingCentre(width, Metrics::kControlHeight));
    take(gapAfter);
}

void placeIconButton(juce::Rectangle<std::int32_t>& area, juce::Component& button, const Edge edge = Edge::Left)
{
    placeControl(area, button, Metrics::kTopBarButtonWidth, Metrics::kGap, edge);
}

template <typename Value, typename Typed>
TypedField::Callbacks fieldCallbacks(std::optional<Value> (*parse)(std::string_view), Typed typed,
                                     const juce::String& problem)
{
    return {.problem = [parse, problem](const juce::String& text)
            { return parse(text.toStdString()) ? std::nullopt : std::optional(problem); },
            .committed =
                [parse, typed = std::move(typed)](const juce::String& text)
            {
                if (const auto value = parse(text.toStdString()))
                {
                    typed(*value);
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
    onChosen_(index);
}

TopBar::TopBar(Callbacks callbacks)
    : menu_(kMenuLabel, iconPath(BinaryData::menu_svg, BinaryData::menu_svgSize), kIconButtonStyle),
      tabs_(std::move(callbacks.viewChosen)),
      undo_("Undo", iconPath(BinaryData::undo_svg, BinaryData::undo_svgSize), kIconButtonStyle),
      redo_("Redo", iconPath(BinaryData::redo_svg, BinaryData::redo_svgSize), kIconButtonStyle),
      soundOnIcon_(iconPath(BinaryData::volume_up_svg, BinaryData::volume_up_svgSize)),
      soundOffIcon_(iconPath(BinaryData::volume_off_svg, BinaryData::volume_off_svgSize)),
      previewSound_(kPreviewSoundLabel, soundOnIcon_, kIconButtonStyle),
      panic_(kPanicLabel, iconPath(BinaryData::priority_high_svg, BinaryData::priority_high_svgSize), kIconButtonStyle),
      followOnIcon_(iconPath(BinaryData::sync_svg, BinaryData::sync_svgSize)),
      followOffIcon_(iconPath(BinaryData::sync_disabled_svg, BinaryData::sync_disabled_svgSize)),
      followHost_(kFollowHostLabel, followOnIcon_, kIconButtonStyle),
      tempo_(fieldCallbacks(parseTempo, std::move(callbacks.tempoTyped), "Type " + tempoRule())),
      tempoUnit_({}, textOf(kTempoUnit)),
      signature_(fieldCallbacks(parseTimeSignature, std::move(callbacks.signatureTyped),
                                juce::String("Type ") + kSignatureRule))
{
    menu_.onClick = [this, newSketch = std::move(callbacks.newSketch), settings = std::move(callbacks.settings)]
    {
        auto menu = themedMenu(*this);
        menu.addItem("New sketch", newSketch);
        menu.addItem("Settings", settings);
        menu_.setToggleState(true, juce::dontSendNotification);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&menu_),
                           [safe = SafePointer(this)](std::int32_t)
                           {
                               if (safe != nullptr)
                               {
                                   safe->menu_.setToggleState(false, juce::dontSendNotification);
                               }
                           });
    };
    undo_.onClick = std::move(callbacks.undo);
    redo_.onClick = std::move(callbacks.redo);
    previewSound_.onClick = [this, changed = std::move(callbacks.previewSoundChanged)]
    {
        showPreviewSound(!previewSoundOn_);
        changed(previewSoundOn_);
    };
    panic_.onClick = std::move(callbacks.panic);
    followHost_.onClick = [this, changed = std::move(callbacks.followHostChanged)]
    {
        showFollowHost(!followHostOn_);
        changed(followHostOn_);
    };
    setHint(menu_, {.label = kMenuLabel, .text = "Start a new sketch or open the settings."});
    setHint(panic_, {.label = kPanicLabel, .text = "Stops playback and silences every note, stuck ones too."});
    showHistory({});
    showPreviewSound(previewSoundOn_);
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
    showFollowHost(followHostOn_);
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

void TopBar::showTransport(const bool followHost, const double bpm, const analysis::TimeSignature& signature)
{
    if (followHost != followHostOn_)
    {
        showFollowHost(followHost);
    }
    tempo_.show(tempoText(bpm));
    signature_.show(signatureText(signature));
}

void TopBar::showFollowHost(const bool on)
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
    placeText(area, signature_, kWidestSignature, Metrics::kGap);
    placeText(area, tempoUnit_, tempoUnit_.getText(), Metrics::kGap / 2);
    placeText(area, tempo_, std::format("{:.2f}", kMaxInternalBpm), Metrics::kGap);
    placeIconButton(area, followHost_, Edge::Right);
    const std::int32_t historyLength = kHistoryButtonCount * (Metrics::kTopBarButtonWidth + Metrics::kGap);
    tabs_.setBounds(area.removeFromLeft(std::max(0, area.getWidth() - historyLength)));
    area.setLeft(tabsRight() + Metrics::kGap);
    placeIconButton(area, undo_);
    placeIconButton(area, redo_);
}

void TopBar::placeText(juce::Rectangle<std::int32_t>& area, juce::Component& text, const juce::String& widestText,
                       const std::int32_t gapAfter)
{
    const std::int32_t width = textWidth(textFont(*this), widestText) + 2 * Metrics::kGap;
    text.setBounds(area.removeFromRight(width).reduced(0, Metrics::kGap / 2));
    area.removeFromRight(gapAfter);
}

void TopBar::lookAndFeelChanged()
{
    tempoUnit_.setFont(textFont(*this));
    tempoUnit_.setColour(juce::Label::textColourId, paletteOf(*this).parchment);
    tabs_.resized();
    resized();
}

} // namespace guitarcomposer::plugin
