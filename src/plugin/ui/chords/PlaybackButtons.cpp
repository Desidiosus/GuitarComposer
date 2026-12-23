// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/PlaybackButtons.h"

#include "BinaryData.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Theme.h"

#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kPlaybackLabel = "Playback";
constexpr auto kLoopLabel = "Loop";

} // namespace

PlaybackButtons::PlaybackButtons(Callbacks callbacks)
    : callbacks_(std::move(callbacks)), loopOffIcon_(iconPath(BinaryData::repeat_svg, BinaryData::repeat_svgSize)),
      loopOnIcon_(iconPath(BinaryData::repeat_on_svg, BinaryData::repeat_on_svgSize)),
      playStop_("Play", playIcon(), kPlayButtonStyle), loop_("Loop", loopOffIcon_, kIconButtonStyle)
{
    playStop_.onClick = [this]
    {
        if (playing_)
        {
            callbacks_.onStop();
        }
        else
        {
            callbacks_.onPlay();
        }
    };
    loop_.onClick = [this]
    {
        loopOn_ = !loopOn_;
        updateLoop();
        callbacks_.onLoopChange(loopOn_);
    };
    setHint(loop_, {.label = kLoopLabel, .text = "Play this section again and again"});
    updatePlayStop();
    addAndMakeVisible(playStop_);
    addAndMakeVisible(loop_);
    disableClickFocus(*this, TabStop::Keep);
}

void PlaybackButtons::setCanPlay(const bool canPlay)
{
    canPlay_ = canPlay;
    updatePlayStop();
}

void PlaybackButtons::setPlaybackState(const bool playing, const bool loop)
{
    if (std::exchange(playing_, playing) != playing)
    {
        updatePlayStop();
    }
    if (std::exchange(loopOn_, loop) != loop)
    {
        updateLoop();
    }
}

std::int32_t PlaybackButtons::preferredWidth(const std::int32_t height)
{
    return 2 * height + Metrics::kGap;
}

void PlaybackButtons::updatePlayStop()
{
    setPlayOrStop(playStop_, playing_);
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

void PlaybackButtons::updateLoop()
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
