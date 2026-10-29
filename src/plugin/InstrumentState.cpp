// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/InstrumentState.h"

#include "plugin/StateValues.h"

#include <algorithm>
#include <optional>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

std::optional<guitar::Tuning> storedTuning(const juce::ValueTree& instrument,
                                           const guitar::TuningCatalogue& tunings)
{
    const auto id = instrument.getProperty(ids::kTuningId).toString().toStdString();
    if (id == guitar::kCustomTuningId)
    {
        auto custom =
            guitar::parseTuning(instrument.getProperty(ids::kCustomTuning).toString().toStdString());
        return custom ? std::optional(*std::move(custom)) : std::nullopt;
    }
    if (const auto* tuning = tunings.find(id))
    {
        return *tuning;
    }
    return std::nullopt;
}

void storeTuning(juce::ValueTree& instrument, const guitar::Tuning& tuning)
{
    const bool custom = tuning.category == guitar::TuningCategory::Custom;
    instrument.setProperty(ids::kTuningId, juce::String(custom ? guitar::kCustomTuningId : tuning.id),
                           nullptr);
    instrument.setProperty(ids::kCustomTuning, custom ? juce::String(guitar::formatTuning(tuning)) : "",
                           nullptr);
}

} // namespace

void storeCapo(juce::ValueTree& instrument, const int capo)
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
    if (const auto& capo = saved.getProperty(ids::kCapo); isIntegerIn(capo, 0, kHighestCapo))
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

bool storeSongChanges(juce::ValueTree& instrument, const guitar::Profile& before,
                      const guitar::Profile& after)
{
    const bool tuningChanged = after.tuning != before.tuning;
    const bool capoChanged = after.capo != before.capo;
    if (tuningChanged)
    {
        storeTuning(instrument, after.tuning);
    }
    if (capoChanged)
    {
        storeCapo(instrument, after.capo);
    }
    return tuningChanged || capoChanged;
}

} // namespace guitarcomposer::plugin
