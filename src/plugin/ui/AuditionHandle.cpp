// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/AuditionHandle.h"

#include <utility>

namespace guitarcomposer::plugin
{

AuditionHandle::AuditionHandle(GuitarComposerProcessor& processor, std::function<void()> ended)
    : processor_(processor), ended_(std::move(ended))
{
}

void AuditionHandle::play(const MidiClip& clip)
{
    id_ = processor_.audition(clip);
}

void AuditionHandle::stop()
{
    processor_.stopAudition();
    end();
}

void AuditionHandle::checkEnded()
{
    if (id_ && !processor_.auditionPlaying(*id_))
    {
        end();
    }
}

void AuditionHandle::end()
{
    id_.reset();
    ended_();
}

} // namespace guitarcomposer::plugin
