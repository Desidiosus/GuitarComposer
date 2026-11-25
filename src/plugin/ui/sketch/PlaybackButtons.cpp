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
      playStop_("Play", playIcon_, kToolbarButtonStyle),
      loop_("Loop", iconPath(BinaryData::repeat_svg, BinaryData::repeat_svgSize), kToolbarButtonStyle)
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
    loop_.setClickingTogglesState(true);
    loop_.onClick = [this] { callbacks_.loopChanged(loop_.getToggleState()); };
    setHint(loop_, {.label = kPlaybackLabel, .text = "Play this section again and again"});
    showPlayStop();
    addAndMakeVisible(playStop_);
    addAndMakeVisible(loop_);
}

void PlaybackButtons::setCanPlay(const bool canPlay)
{
    canPlay_ = canPlay;
    playStop_.setEnabled(playing_ || canPlay_);
}

void PlaybackButtons::show(const bool playing, const bool loop)
{
    if (std::exchange(playing_, playing) != playing)
    {
        showPlayStop();
    }
    loop_.setToggleState(loop, juce::dontSendNotification);
}

std::int32_t PlaybackButtons::preferredWidth(const std::int32_t height)
{
    return 2 * height + Metrics::kGap;
}

void PlaybackButtons::showPlayStop()
{
    playStop_.setIcon(playing_ ? stopIcon_ : playIcon_);
    playStop_.setButtonText(playing_ ? "Stop" : "Play");
    setHint(playStop_, {.label = kPlaybackLabel, .text = playing_ ? "Stop playback" : "Play this section"});
    playStop_.setEnabled(playing_ || canPlay_);
}

void PlaybackButtons::resized()
{
    auto area = getLocalBounds();
    playStop_.setBounds(area.removeFromLeft(area.getHeight()));
    area.removeFromLeft(Metrics::kGap);
    loop_.setBounds(area.removeFromLeft(area.getHeight()));
}

} // namespace guitarcomposer::plugin
