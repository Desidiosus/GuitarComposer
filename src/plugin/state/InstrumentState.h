// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/guitar/instrument/TuningCatalogue.h"
#include "plugin/settings/UserSettings.h"

#include <cstdint>
#include <juce_data_structures/juce_data_structures.h>
#include <string>

namespace guitarcomposer::plugin
{

namespace ids
{
inline const juce::Identifier kInstrument{"Instrument"};
inline const juce::Identifier kTuningId{"tuningId"};
inline const juce::Identifier kCustomTuning{"customTuning"};
inline const juce::Identifier kCapo{"capo"};
} // namespace ids

inline constexpr std::int32_t kHighestCapo = 12;
static_assert(kHighestCapo < kMinNeckFrets);

inline std::string capoName(const std::int32_t capo)
{
    return capo == 0 ? "No capo" : "Capo " + std::to_string(capo);
}

juce::ValueTree makeDefaultInstrument();
juce::ValueTree restoreInstrument(const juce::ValueTree& saved, const guitar::TuningCatalogue& tunings);

guitar::Profile profileFrom(const juce::ValueTree& instrument, const HandSettings& hand,
                            const guitar::TuningCatalogue& tunings);

std::int32_t highestCapoBelow(std::int32_t highestFret);

void storeTuning(juce::ValueTree& instrument, const guitar::Tuning& tuning);
void storeCapo(juce::ValueTree& instrument, std::int32_t capo);

} // namespace guitarcomposer::plugin
