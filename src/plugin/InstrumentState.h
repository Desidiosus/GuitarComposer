// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Profile.h"
#include "engine/guitar/TuningCatalogue.h"
#include "plugin/UserSettings.h"

#include <juce_data_structures/juce_data_structures.h>

namespace guitarcomposer::plugin
{

namespace ids
{
inline const juce::Identifier kInstrument{"Instrument"};
inline const juce::Identifier kTuningId{"tuningId"};
inline const juce::Identifier kCustomTuning{"customTuning"};
inline const juce::Identifier kCapo{"capo"};
} // namespace ids

inline constexpr int kHighestCapo = guitar::kFretLimit - 1;

juce::ValueTree makeDefaultInstrument();
juce::ValueTree restoreInstrument(const juce::ValueTree& saved, const guitar::TuningCatalogue& tunings);

guitar::Profile profileFrom(const juce::ValueTree& instrument, const HandSettings& hand,
                            const guitar::TuningCatalogue& tunings);

void storeCapo(juce::ValueTree& instrument, int capo);

bool storeSongChanges(juce::ValueTree& instrument, const guitar::Profile& before,
                      const guitar::Profile& after);

} // namespace guitarcomposer::plugin
