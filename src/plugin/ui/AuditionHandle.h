// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/PluginProcessor.h"
#include "plugin/audio/AuditionPlayer.h"
#include "plugin/midi/MidiClip.h"

#include <functional>
#include <optional>

namespace guitarcomposer::plugin
{

/// Call checkEnded() often to notice when the audition ends. An audition started elsewhere ends it too.
class AuditionHandle
{
  public:
    AuditionHandle(GuitarComposerProcessor& processor, std::function<void()> ended);

    void play(const MidiClip& clip);
    void stop();
    void checkEnded();

  private:
    void end();

    GuitarComposerProcessor& processor_;
    std::function<void()> ended_;
    std::optional<AuditionId> id_;
};

} // namespace guitarcomposer::plugin
