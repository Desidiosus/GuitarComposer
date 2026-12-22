// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/session/Section.h"
#include "engine/theory/time/Meter.h"
#include "plugin/midi/MidiClip.h"

namespace guitarcomposer::plugin
{

MidiClip sectionClip(const session::Section& section, const theory::Meter& songMeter);

} // namespace guitarcomposer::plugin
