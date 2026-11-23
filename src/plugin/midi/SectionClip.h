// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "engine/sketch/Section.h"
#include "plugin/midi/MidiClip.h"

namespace guitarcomposer::plugin
{

MidiClip sectionClip(const sketch::Section& section, const analysis::Meter& songMeter);

} // namespace guitarcomposer::plugin
