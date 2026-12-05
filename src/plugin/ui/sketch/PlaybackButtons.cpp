// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/PlaybackButtons.h"

#include "BinaryData.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kPlaybackLabel = "Playback";

} // namespace

PlaybackButtons::PlaybackButtons(Callbacks callbacks)
    : callbacks_(std::move(callbacks)), playIcon_(iconPath(BinaryData::play_arrow_svg, BinaryData::play_arrow_svgSize)),
      stopIcon_(iconPath(BinaryData::stop_svg, BinaryData::stop_svgSize)),
      loopOffIcon_(iconPath(BinaryData::repeat_svg, BinaryData::repeat_svgSize)),
      loopOnIcon_(iconPath(BinaryData::repeat_on_svg, BinaryData::repeat_on_svgSize)),
      playStop_("Play", playIcon_, kPlayButtonStyle), loop_("Loop", loopOffIcon_, kIconButtonStyle)
{
    playStop_.onClick = [this]
    {
        if (playing_)
        {
            callbacks_.stop();
        }
        else
        {
            callbacks_.play();
        }
    };
    loop_.onClick = [this]
    {
        loopOn_ = !loopOn_;
        showLoop();
        callbacks_.loopChanged(loopOn_);
    };
    setHint(loop_, {.label = kPlaybackLabel, .text = "Play this section again and again"});
    showPlayStop();
    addAndMakeVisible(playStop_);
    addAndMakeVisible(loop_);
    leaveFocusAlone(*this, TabStop::Keep);
}

void PlaybackButtons::setCanPlay(const bool canPlay)
{
    canPlay_ = canPlay;
    showPlayStop();
}

void PlaybackButtons::show(const bool playing, const bool loop)
{
    if (std::exchange(playing_, playing) != playing)
    {
        showPlayStop();
    }
    if (std::exchange(loopOn_, loop) != loop)
    {
        showLoop();
    }
}

std::int32_t PlaybackButtons::preferredWidth(const std::int32_t height)
{
    return 2 * height + Metrics::kGap;
}

void PlaybackButtons::showPlayStop()
{
    playStop_.setIcon(playing_ ? stopIcon_ : playIcon_);
    playStop_.setButtonText(playing_ ? "Stop" : "Play");
    setHint(playStop_, {.label = kPlaybackLabel, .text = playStopHint()});
    playStop_.setEnabled(playing_ || canPlay_);
}

juce::String PlaybackButtons::playStopHint() const
{
    if (playing_)
    {
        return "Stop playback";
    }
    return canPlay_ ? "Play this section" : "Add a chord to play this section.";
}

void PlaybackButtons::showLoop()
{
    loop_.setIcon(loopOn_ ? loopOnIcon_ : loopOffIcon_);
}

void PlaybackButtons::resized()
{
    auto area = getLocalBounds();
    playStop_.setBounds(area.removeFromLeft(area.getHeight()));
    area.removeFromLeft(Metrics::kGap);
    loop_.setBounds(area.removeFromLeft(area.getHeight()));
}

} // namespace guitarcomposer::plugin
