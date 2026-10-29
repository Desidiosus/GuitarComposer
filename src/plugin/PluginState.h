// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/TuningCatalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "plugin/StateValues.h"

#include <juce_data_structures/juce_data_structures.h>
#include <optional>

namespace guitarcomposer::plugin
{

namespace ids
{
inline const juce::Identifier kState{"GuitarComposerState"};
inline const juce::Identifier kFormatVersion{"formatVersion"};
inline const juce::Identifier kPreferences{"Preferences"};
inline const juce::Identifier kPreviewSound{"previewSound"};
inline const juce::Identifier kSymbolStyle{"symbolStyle"};
inline const juce::Identifier kAccidentals{"accidentals"};
inline const juce::Identifier kShowSlashBass{"showSlashBass"};
inline const juce::Identifier kSpelling{"spelling"};
inline const juce::Identifier kOctaves{"octaves"};
inline const juce::Identifier kNumeralReference{"numeralReference"};
inline const juce::Identifier kInversionStyle{"inversionStyle"};
inline const juce::Identifier kSecondaryNumerals{"secondaryNumerals"};
} // namespace ids

// Bump this whenever the stored layout changes, and migrate older documents in restoreState().
inline constexpr int kCurrentStateVersion = 2;

juce::ValueTree makeDefaultState();
std::optional<juce::ValueTree> restoreState(const juce::XmlElement& xml,
                                            const guitar::TuningCatalogue& tunings);
theory::DisplayOptions displayOptionsFrom(const juce::ValueTree& preferences);
void storeDisplayOptions(juce::ValueTree preferences, const theory::DisplayOptions& options);

} // namespace guitarcomposer::plugin
