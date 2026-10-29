// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/TuningCatalogue.h"

#include <juce_data_structures/juce_data_structures.h>
#include <optional>

namespace guitarcomposer::plugin
{

namespace ids
{
inline const juce::Identifier kState{"GuitarComposerState"};
inline const juce::Identifier kFormatVersion{"formatVersion"};
inline const juce::Identifier kPreviewSound{"previewSound"};
} // namespace ids

// Bump this whenever the stored layout changes, and migrate older documents in restoreState().
inline constexpr int kCurrentStateVersion = 3;

juce::ValueTree makeDefaultState();
std::optional<juce::ValueTree> restoreState(const juce::XmlElement& xml,
                                            const guitar::TuningCatalogue& tunings);

} // namespace guitarcomposer::plugin
