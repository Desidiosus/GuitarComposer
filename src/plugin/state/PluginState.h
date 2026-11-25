// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/TuningCatalogue.h"
#include "engine/sketch/Sketch.h"
#include "engine/theory/Catalogue.h"
#include "plugin/sketch/ScaleColour.h"
#include "plugin/state/InstrumentState.h"

#include <cstdint>
#include <juce_data_structures/juce_data_structures.h>
#include <memory>
#include <optional>

namespace guitarcomposer::plugin
{

namespace ids
{
inline const juce::Identifier kState{"GuitarComposerState"};
inline const juce::Identifier kFormatVersion{"formatVersion"};
inline const juce::Identifier kPreviewSound{"previewSound"};
inline const juce::Identifier kOpenSection{"openSection"};
inline const juce::Identifier kScaleColour{"scaleColour"};
inline const juce::Identifier kLoopSection{"loopSection"};
} // namespace ids

// Bump this whenever the stored layout changes, and migrate older documents in restoreState().
inline constexpr std::int32_t kCurrentStateVersion = 4;

struct PluginState
{
    SongInstrument instrument;
    bool previewSound = true;
    sketch::Sketch sketch;
    sketch::SectionId openSection{};
    ScaleColour scaleColour = kDefaultScaleColour;
    bool loopSection = false;
};

std::unique_ptr<juce::XmlElement> stateXml(const PluginState& state);
std::optional<PluginState> restoreState(const juce::XmlElement& xml, const guitar::TuningCatalogue& tunings,
                                        const theory::Catalogue& catalogue);

} // namespace guitarcomposer::plugin
