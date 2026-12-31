// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/IconButton.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class PlaybackButtons final : public juce::Component
{
  public:
    struct Callbacks
    {
        std::function<void()> onPlay;
        std::function<void()> onStop;
        std::function<void(bool)> onLoopChange;
    };

    explicit PlaybackButtons(Callbacks callbacks);

    void setCanPlay(bool canPlay);
    void setPlaying(bool playing);
    void setLoopEnabled(bool enabled);
    [[nodiscard]] static std::int32_t preferredWidth(std::int32_t height);

    void resized() override;

  private:
    void updatePlayStop();
    [[nodiscard]] juce::String playStopHint() const;
    void updateLoop();

    Callbacks callbacks_;
    juce::Path loopOffIcon_;
    juce::Path loopOnIcon_;
    IconButton playStop_;
    IconButton loop_;
    bool playing_ = false;
    bool loopOn_ = false;
    bool canPlay_ = false;
};

} // namespace guitarcomposer::plugin
