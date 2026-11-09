// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/InstrumentState.h"

#include "plugin/state/StateValues.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

std::optional<guitar::Tuning> storedTuning(const juce::ValueTree& instrument, const guitar::TuningCatalogue& tunings)
{
    const auto id = instrument.getProperty(ids::kTuningId).toString().toStdString();
    if (id == guitar::kCustomTuningId)
    {
        auto custom = guitar::parseTuning(instrument.getProperty(ids::kCustomTuning).toString().toStdString());
        return custom ? std::optional(*std::move(custom)) : std::nullopt;
    }
    const auto* tuning = tunings.find(id);
    return tuning != nullptr ? std::optional(*tuning) : std::nullopt;
}

} // namespace

SongInstrument SongInstrument::withTuning(const guitar::Tuning& tuning) const
{
    auto instrument = *this;
    if (guitar::isSupportedTuning(tuning))
    {
        instrument.tuning_ = tuning;
    }
    return instrument;
}

SongInstrument SongInstrument::withCapo(const std::int32_t capo) const
{
    auto instrument = *this;
    instrument.capo_ = std::clamp(capo, 0, kHighestCapo);
    return instrument;
}

juce::ValueTree instrumentTree(const SongInstrument& instrument)
{
    const auto& tuning = instrument.tuning();
    const bool custom = tuning.category == guitar::TuningCategory::Custom;
    return juce::ValueTree(
        ids::kInstrument,
        {{.name = ids::kTuningId, .value = juce::String(custom ? guitar::kCustomTuningId : tuning.id)},
         {.name = ids::kCustomTuning, .value = custom ? juce::String(guitar::formatTuning(tuning)) : ""},
         {.name = ids::kCapo, .value = instrument.capo()}});
}

SongInstrument restoreInstrument(const juce::ValueTree& saved, const guitar::TuningCatalogue& tunings)
{
    SongInstrument instrument;
    if (const auto tuning = storedTuning(saved, tunings))
    {
        instrument = instrument.withTuning(*tuning);
    }
    if (const auto& capo = saved.getProperty(ids::kCapo); isIntegerIn(capo, 0, guitar::kFretLimit - 1))
    {
        instrument = instrument.withCapo(capo);
    }
    return instrument;
}

guitar::Profile profileFrom(const SongInstrument& instrument, const HandSettings& hand)
{
    return withHand(guitar::Profile{.tuning = instrument.tuning(), .capo = instrument.capo()}, hand);
}

std::int32_t highestCapoBelow(const std::int32_t highestFret)
{
    return std::min(kHighestCapo, highestFret - 1);
}

} // namespace guitarcomposer::plugin
