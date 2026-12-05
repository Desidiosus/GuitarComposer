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
        std::function<void()> play;
        std::function<void()> stop;
        std::function<void(bool)> loopChanged;
    };

    explicit PlaybackButtons(Callbacks callbacks);

    void setCanPlay(bool canPlay);
    void show(bool playing, bool loop);
    [[nodiscard]] static std::int32_t preferredWidth(std::int32_t height);

    void resized() override;

  private:
    void showPlayStop();
    [[nodiscard]] juce::String playStopHint() const;
    void showLoop();

    Callbacks callbacks_;
    juce::Path playIcon_;
    juce::Path stopIcon_;
    juce::Path loopOffIcon_;
    juce::Path loopOnIcon_;
    IconButton playStop_;
    IconButton loop_;
    bool playing_ = false;
    bool loopOn_ = false;
    bool canPlay_ = false;
};

} // namespace guitarcomposer::plugin
