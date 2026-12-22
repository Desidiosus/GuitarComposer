// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/session/Section.h"
#include "plugin/ui/Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace guitarcomposer::plugin
{

juce::Colour roleColour(const Palette& palette, std::optional<session::SectionRole> role);

} // namespace guitarcomposer::plugin
