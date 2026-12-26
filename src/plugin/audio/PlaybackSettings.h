// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/math/FloatCompare.h"
#include "engine/theory/time/Meter.h"
#include "plugin/audio/InternalTransport.h"

namespace guitarcomposer::plugin
{

struct PlaybackSettings
{
    bool followHost = true;
    double internalBpm = kDefaultInternalBpm;
    theory::TimeSignature internalSignature{};
    bool loopSection = false;
    bool previewSound = true;

    bool operator==(const PlaybackSettings& other) const
    {
        return followHost == other.followHost && math::almostEqual(internalBpm, other.internalBpm) &&
               internalSignature == other.internalSignature && loopSection == other.loopSection &&
               previewSound == other.previewSound;
    }
};

} // namespace guitarcomposer::plugin
