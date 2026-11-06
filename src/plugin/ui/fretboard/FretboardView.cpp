// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/fretboard/FretboardView.h"

#include "plugin/FretboardNotes.h"
#include "plugin/InstrumentState.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

#include <algorithm>
#include <optional>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kTuningMenuWidth = 190;
constexpr std::int32_t kCapoMenuWidth = 100;
constexpr std::int32_t kScrollBarThickness = 8;
constexpr std::int32_t kFirstItemId = 1;

juce::String tuningName(const guitar::Tuning& tuning)
{
    return tuning.id == guitar::kCustomTuningId ? juce::String("Custom") : juce::String::fromUTF8(tuning.name.c_str());
}

} // namespace

FretboardView::FretboardView(const guitar::TuningCatalogue& tunings)
{
    fillTunings(tunings);
    setHint(tuning_, {.label = "Tuning", .text = "Changes the guitar's tuning for this project."});
    setHint(capo_, {.label = "Capo", .text = "Sets the capo fret for this project."});
    tuning_.onChange = [this]
    {
        if (const auto index = tuning_.getSelectedId() - kFirstItemId;
            index >= 0 && index < static_cast<std::int32_t>(listed_.size()) && onTuningChosen)
        {
            onTuningChosen(*listed_[static_cast<std::size_t>(index)]);
        }
    };
    capo_.onCapoChosen = [this](const std::int32_t capo)
    {
        if (onCapoChosen)
        {
            onCapoChosen(capo);
        }
    };
    board_.onClick = [this](const FretClick& click)
    {
        if (onNoteClicked)
        {
            onNoteClicked(click);
        }
    };

    viewport_.setViewedComponent(&board_, false);
    viewport_.setScrollBarsShown(false, true);
    addAndMakeVisible(tuning_);
    addAndMakeVisible(capo_);
    addAndMakeVisible(viewport_);
}

void FretboardView::fillTunings(const guitar::TuningCatalogue& tunings)
{
    listed_ = menuTunings(tunings);
    std::optional<guitar::TuningCategory> category;
    for (std::size_t index = 0; index < listed_.size(); ++index)
    {
        const auto& tuning = *listed_[index];
        if (tuning.category != category)
        {
            category = tuning.category;
            tuning_.addSectionHeading(juce::String(std::string(guitar::categoryName(tuning.category))));
        }
        tuning_.addItem(tuningName(tuning), static_cast<std::int32_t>(index) + kFirstItemId);
    }
}

void FretboardView::showTuning(const guitar::Tuning& tuning)
{
    const auto found =
        std::ranges::find_if(listed_, [&tuning](const guitar::Tuning* listed) { return *listed == tuning; });
    if (found != listed_.end())
    {
        tuning_.setSelectedId(static_cast<std::int32_t>(found - listed_.begin()) + kFirstItemId,
                              juce::dontSendNotification);
        return;
    }
    tuning_.setSelectedId(0, juce::dontSendNotification);
    tuning_.setText(tuningName(tuning), juce::dontSendNotification);
}

void FretboardView::setModel(const FretboardModel& model)
{
    showTuning(model.tuning);
    capo_.show(model.neck.capo, std::min(kHighestCapo, model.neck.highestFret - 1));
    const bool flipped = model.neck.leftHanded != leftHanded_;
    const auto distance = flipped ? 0 : scrolledFromNut();
    leftHanded_ = model.neck.leftHanded;
    board_.setModel(model);
    scrollFromNut(distance);
}

std::int32_t FretboardView::headerHeight() const
{
    return widthForFont(*this, Metrics::kControlHeight);
}

std::int32_t FretboardView::scrollBarThickness() const
{
    return widthForFont(*this, kScrollBarThickness);
}

std::int32_t FretboardView::preferredHeight() const
{
    return 2 * Metrics::kGutter + headerHeight() + Metrics::kGap + board_.preferredHeight() + scrollBarThickness();
}

void FretboardView::paint(juce::Graphics& g)
{
    g.setColour(paletteOf(*this).raised);
    g.fillRoundedRectangle(getLocalBounds().toFloat(), Metrics::kCornerRadius);
}

void FretboardView::lookAndFeelChanged()
{
    resized();
}

void FretboardView::resized()
{
    viewport_.setScrollBarThickness(scrollBarThickness());
    auto area = getLocalBounds().reduced(Metrics::kGutter);
    auto header = area.removeFromTop(headerHeight());
    capo_.setBounds(header.removeFromRight(widthForFont(*this, kCapoMenuWidth)));
    header.removeFromRight(Metrics::kGap);
    tuning_.setBounds(header.removeFromRight(widthForFont(*this, kTuningMenuWidth)));
    area.removeFromTop(Metrics::kGap);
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
