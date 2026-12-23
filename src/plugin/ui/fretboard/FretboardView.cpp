// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/fretboard/FretboardView.h"

#include "BinaryData.h"
#include "plugin/Utf8Text.h"
#include "plugin/guitar/FretboardNotes.h"
#include "plugin/ui/Depth.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/fretboard/TuningAndCapo.h"

#include <algorithm>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kSettingsLabel = "Fretboard settings";

juce::String tuningName(const guitar::Tuning& tuning)
{
    return tuning.id == guitar::kCustomTuningId ? juce::String("Custom") : textOf(tuning.name);
}

juce::String groupName(const guitar::TuningCategory category)
{
    const auto name = textOf(guitar::categoryName(category));
    return name.substring(0, 1).toUpperCase() + name.substring(1);
}

} // namespace

FretboardView::FretboardView(const guitar::TuningCatalogue& tunings, Callbacks callbacks)
    : settingsButton_(kSettingsLabel, iconPath(BinaryData::settings_svg, BinaryData::settings_svgSize),
                      kIconButtonStyle)
{
    setTuningItems(tunings);
    setHint(tuning_, {.label = "Tuning", .text = "Changes the guitar's tuning for this project."});
    setHint(capo_, {.label = "Capo", .text = "Sets the capo fret for this project."});
    tuning_.onChoose = std::move(callbacks.onTuningChange);
    capo_.onChoose = std::move(callbacks.onCapoChange);
    board_.onClick = std::move(callbacks.onNoteClick);
    board_.onEdit = std::move(callbacks.onNoteEdit);

    viewport_.setViewedComponent(&board_, false);
    viewport_.setScrollBarsShown(false, true);
    disableClickFocus(settingsButton_, TabStop::Keep);
    settingsButton_.onClick = [this] { openSettings(); };
    setHint(settingsButton_, {.label = kSettingsLabel, .text = "Change the tuning and the capo."});
    addAndMakeVisible(settingsButton_);
    addAndMakeVisible(viewport_);
}

FretboardView::~FretboardView()
{
    if (settingsPopup_ != nullptr)
    {
        settingsPopup_->close();
    }
}

void FretboardView::openSettings()
{
    settingsPopup_ =
        &FieldPopup::open(std::make_unique<TuningAndCapo>(tuning_, capo_, *this), *this, PopupEdge::Left, Metrics::kGap,
                          [this] { settingsButton_.setToggleState(false, juce::dontSendNotification); });
    settingsButton_.setToggleState(true, juce::dontSendNotification);
}

void FretboardView::setTuningItems(const guitar::TuningCatalogue& tunings)
{
    std::vector<ValueMenu<guitar::Tuning>::Entry> entries;
    for (const auto& tuning : tunings.supportedTunings())
    {
        entries.push_back({.value = tuning, .label = tuningName(tuning), .group = groupName(tuning.category)});
    }
    tuning_.setItems(std::move(entries));
}

void FretboardView::setTuning(const guitar::Tuning& tuning)
{
    if (!tuning_.setValue(tuning))
    {
        tuning_.setText(tuningName(tuning), juce::dontSendNotification);
    }
}

void FretboardView::setModel(const FretboardModel& model)
{
    setTuning(model.tuning);
    capo_.setCapo(model.neck.capo, model.highestCapo);
    const bool flipped = model.neck.leftHanded != leftHanded_;
    const auto distance = flipped ? 0 : scrolledFromNut();
    leftHanded_ = model.neck.leftHanded;
    board_.setModel(model);
    scrollFromNut(distance);
}

void FretboardView::scrollIntoView(const guitar::Shape& shape)
{
    const auto area = board_.rangeOf(shape);
    if (!area)
    {
        return;
    }
    const auto left =
        scrolledIntoView(static_cast<float>(viewport_.getViewPositionX()), static_cast<float>(viewport_.getViewWidth()),
                         *area, leftHanded_ ? PreferredEdge::Right : PreferredEdge::Left);
    viewport_.setViewPosition(juce::roundToInt(left), 0);
}

juce::Rectangle<std::int32_t> FretboardView::sidePanelArea() const
{
    return getLocalBounds().withWidth(scaledToFont(*this, Metrics::kSidePanelWidth));
}

std::int32_t FretboardView::scrollBarThickness() const
{
    return scaledToFont(*this, Metrics::kScrollBarThickness);
}

std::int32_t FretboardView::preferredHeight() const
{
    return Metrics::kGutter + board_.preferredHeight() + scrollBarThickness();
}

void FretboardView::paint(juce::Graphics& g)
{
    fillPanel(g, *this, getLocalBounds().toFloat());
    paintSidePanel(g, paletteOf(*this), sidePanelArea().toFloat());
}

void FretboardView::lookAndFeelChanged()
{
    resized();
}

void FretboardView::resized()
{
    viewport_.setScrollBarThickness(scrollBarThickness());
    const auto sidePanel = sidePanelArea();
    const auto buttonSize = scaledToFont(*this, Metrics::kControlHeight);
    settingsButton_.setBounds(sidePanel.withTrimmedTop(Metrics::kGutter)
                                  .removeFromTop(buttonSize)
                                  .withSizeKeepingCentre(buttonSize, buttonSize));
    const auto area = getLocalBounds()
                          .withTrimmedTop(Metrics::kGutter)
                          .withTrimmedRight(Metrics::kGutter)
                          .withLeft(sidePanel.getRight() + Metrics::kGutter);
    viewport_.setBounds(area);
    board_.setAvailableWidth(area.getWidth());
    if (area.getWidth() != viewWidth_)
    {
        viewWidth_ = area.getWidth();
        scrollFromNut(0);
    }
}

std::int32_t FretboardView::scrolledFromNut() const
{
    const auto x = viewport_.getViewPositionX();
    return leftHanded_ ? std::max(0, board_.getWidth() - viewport_.getViewWidth() - x) : x;
}

void FretboardView::scrollFromNut(const std::int32_t distance)
{
    viewport_.setViewPosition(leftHanded_ ? board_.getWidth() - viewport_.getViewWidth() - distance : distance, 0);
}

} // namespace guitarcomposer::plugin
