// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Section.h"
#include "engine/theory/time/Meter.h"
#include "plugin/midi/MidiClip.h"

namespace guitarcomposer::plugin
{

MidiClip sectionClip(const sketch::Section& section, const theory::Meter& songMeter);

} // namespace guitarcomposer::plugin
