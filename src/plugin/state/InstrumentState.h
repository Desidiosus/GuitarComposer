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

/// Holds only supported tunings and capos up to plugin::kHighestCapo.
class SongInstrument
{
  public:
    [[nodiscard]] const guitar::Tuning& tuning() const { return tuning_; }
    [[nodiscard]] std::int32_t capo() const { return capo_; }

    /// Keeps the current tuning when the given one is not supported.
    [[nodiscard]] SongInstrument withTuning(const guitar::Tuning& tuning) const;
    [[nodiscard]] SongInstrument withCapo(std::int32_t capo) const;

    bool operator==(const SongInstrument&) const = default;

  private:
    guitar::Tuning tuning_ = guitar::standardTuning();
    std::int32_t capo_ = 0;
};

inline std::string capoName(const std::int32_t capo)
{
    return capo == 0 ? "No capo" : "Capo " + std::to_string(capo);
}

inline std::string tuningAndCapoText(const guitar::Tuning& tuning, const std::int32_t capo)
{
    return capo == 0 ? tuning.name : tuning.name + ", capo " + std::to_string(capo);
}

juce::ValueTree instrumentTree(const SongInstrument& instrument);
SongInstrument restoreInstrument(const juce::ValueTree& saved, const guitar::TuningCatalogue& tunings);

guitar::Profile profileFrom(const SongInstrument& instrument, const HandSettings& hand);

std::int32_t highestCapoBelow(std::int32_t highestFret);

} // namespace guitarcomposer::plugin
