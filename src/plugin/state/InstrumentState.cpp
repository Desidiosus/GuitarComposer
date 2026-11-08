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
        return custom && guitar::isSupportedTuning(*custom) ? std::optional(*std::move(custom)) : std::nullopt;
    }
    const auto* tuning = tunings.find(id);
    return tuning != nullptr && guitar::isSupportedTuning(*tuning) ? std::optional(*tuning) : std::nullopt;
}

} // namespace

void storeTuning(juce::ValueTree& instrument, const guitar::Tuning& tuning)
{
    const bool custom = tuning.category == guitar::TuningCategory::Custom;
    instrument.setProperty(ids::kTuningId, juce::String(custom ? guitar::kCustomTuningId : tuning.id), nullptr);
    instrument.setProperty(ids::kCustomTuning, custom ? juce::String(guitar::formatTuning(tuning)) : "", nullptr);
}

void storeCapo(juce::ValueTree& instrument, const std::int32_t capo)
{
    instrument.setProperty(ids::kCapo, std::clamp(capo, 0, kHighestCapo), nullptr);
}

juce::ValueTree makeDefaultInstrument()
{
    const guitar::Profile defaults;
    juce::ValueTree instrument(ids::kInstrument);
    storeTuning(instrument, defaults.tuning);
    storeCapo(instrument, defaults.capo);
    return instrument;
}

juce::ValueTree restoreInstrument(const juce::ValueTree& saved, const guitar::TuningCatalogue& tunings)
{
    auto instrument = makeDefaultInstrument();
    if (const auto tuning = storedTuning(saved, tunings))
    {
        storeTuning(instrument, *tuning);
    }
    if (const auto& capo = saved.getProperty(ids::kCapo); isIntegerIn(capo, 0, guitar::kFretLimit - 1))
    {
        storeCapo(instrument, capo);
    }
    return instrument;
}

guitar::Profile profileFrom(const juce::ValueTree& instrument, const HandSettings& hand,
                            const guitar::TuningCatalogue& tunings)
{
    guitar::Profile profile;
    profile.tuning = storedTuning(instrument, tunings).value_or(guitar::standardTuning());
    profile.capo = instrument.getProperty(ids::kCapo, profile.capo);
    return withHand(profile, hand);
}

std::int32_t highestCapoBelow(const std::int32_t highestFret)
{
    return std::min(kHighestCapo, highestFret - 1);
}

} // namespace guitarcomposer::plugin
