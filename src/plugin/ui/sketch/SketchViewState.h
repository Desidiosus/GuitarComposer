// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/sketch/Sketch.h"
#include "engine/theory/scales/Scale.h"
#include "engine/theory/time/Meter.h"
#include "plugin/settings/UserSettings.h"
#include "plugin/sketch/ScaleChordType.h"

#include <memory>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

struct SketchViewState
{
    HandSettings hand;
    FretboardSettings fretboard;
    bool leftHanded = false;
    ChordNameSettings chordNames;
    ChordRowSettings chordRow;
    guitar::Profile profile;
    std::shared_ptr<const sketch::Sketch> sketch;
    std::optional<theory::Scale> scale;
    sketch::SectionId currentSection{};
    std::vector<sketch::SectionId> selectedSections;
    ScaleChordType scaleChordType = kDefaultScaleChordType;
    std::vector<sketch::SectionId> scaleRankingSections;
    theory::Meter songMeter;

    bool operator==(const SketchViewState&) const = default;
};

} // namespace guitarcomposer::plugin
