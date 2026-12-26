// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/AuditionHandle.h"

#include <utility>

namespace guitarcomposer::plugin
{

AuditionHandle::AuditionHandle(GuitarComposerProcessor& processor, std::function<void()> onEnd)
    : processor_(processor), onEnd_(std::move(onEnd))
{
}

void AuditionHandle::play(const MidiClip& clip)
{
    id_ = processor_.playback().audition(clip);
}

void AuditionHandle::stop()
{
    processor_.playback().stopAudition();
    end();
}

void AuditionHandle::checkEnded()
{
    if (id_ && !processor_.playback().auditionPlaying(*id_))
    {
        end();
    }
}

void AuditionHandle::end()
{
    id_.reset();
    onEnd_();
}

} // namespace guitarcomposer::plugin
