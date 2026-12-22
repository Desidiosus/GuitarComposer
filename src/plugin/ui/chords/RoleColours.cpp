// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/RoleColours.h"

#include <utility>

namespace guitarcomposer::plugin
{

juce::Colour roleColour(const Palette& palette, const std::optional<session::SectionRole> role)
{
    if (!role)
    {
        return palette.noRoleLine;
    }
    return palette.roles.at(std::to_underlying(*role));
}

} // namespace guitarcomposer::plugin
