// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/SectionDragButton.h"

#include "BinaryData.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/WordButton.h"

#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kDragLabel = "Drag to DAW";
constexpr auto kCanDragHint = "Drag this section into your DAW as a MIDI clip. Repeats play out in full.";
constexpr auto kCannotDragHint = "Add a chord to drag this section out.";
constexpr auto kDraggingStatus = "Drop it on a track in your DAW";
constexpr auto kClickedStatus = "Drag the button to a track in your DAW";
constexpr auto kFinishedStatus = "Drag finished";
constexpr auto kWriteFailedStatus = "Couldn't save the MIDI file for dragging.";
constexpr auto kNotStartedStatus = "Couldn't start the drag. Try again.";
constexpr std::int32_t kStatusClearMs = 4000;

const char* statusOf(const ClipDragEvent dragEvent)
{
    switch (dragEvent)
    {
    case ClipDragEvent::Started:
        return kDraggingStatus;
    case ClipDragEvent::Finished:
        return kFinishedStatus;
    case ClipDragEvent::WriteFailed:
        return kWriteFailedStatus;
    case ClipDragEvent::NotStarted:
        return kNotStartedStatus;
    }
    std::unreachable();
}

} // namespace

SectionDragButton::SectionDragButton(Callbacks callbacks)
    : callbacks_(std::move(callbacks)), icon_(iconPath(BinaryData::north_east_svg, BinaryData::north_east_svgSize))
{
    setRepaintsOnMouseActivity(true);
    setCanDrag(false);
}

void SectionDragButton::setCanDrag(const bool canDrag)
{
    canDrag_ = canDrag;
    setHint(*this, {.label = kDragLabel, .text = canDrag ? kCanDragHint : kCannotDragHint});
    setMouseCursor(canDrag ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
    repaint();
}

std::int32_t SectionDragButton::preferredWidth() const
{
    return wordButtonWidth(*this, WordButtonStyle::Outlined, kDragLabel, !icon_.isEmpty());
}

void SectionDragButton::paint(juce::Graphics& g)
{
    paintWordButton(g, *this, WordButtonStyle::Outlined, kDragLabel, icon_,
                    {.enabled = canDrag_, .highlighted = isMouseOver(), .pressed = pressed_ || dragging_});
}

void SectionDragButton::mouseDown(const juce::MouseEvent&)
{
    dragStarted_ = false;
    pressed_ = true;
    repaint();
}

void SectionDragButton::mouseDrag(const juce::MouseEvent& event)
{
    if (!canDrag_ || dragStarted_ || event.getDistanceFromDragStart() < kDragStartDistance)
    {
        return;
    }
    dragStarted_ = true;

    dragClipOut(callbacks_.clip(), callbacks_.bpm(), *this,
                [this](const ClipDragEvent dragEvent) { showDragEvent(dragEvent); });
}

void SectionDragButton::mouseUp(const juce::MouseEvent&)
{
    pressed_ = false;
    repaint();
    if (canDrag_ && !dragStarted_)
    {
        showStatus(kClickedStatus);
        startTimer(kStatusClearMs);
    }
}

void SectionDragButton::showDragEvent(const ClipDragEvent dragEvent)
{
    pressed_ = false;
    dragging_ = dragEvent == ClipDragEvent::Started;
    repaint();
    showStatus(statusOf(dragEvent));
    if (dragging_)
    {
        stopTimer();
    }
    else
    {
        startTimer(kStatusClearMs);
    }
}

void SectionDragButton::timerCallback()
{
    stopTimer();
    showStatus({});
}

void SectionDragButton::showStatus(const juce::String& text)
{
    if (onStatus)
    {
        onStatus(text);
    }
}

} // namespace guitarcomposer::plugin
