// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/RoleColours.h"

#include <algorithm>
#include <cstddef>

namespace guitarcomposer::plugin
{

juce::Colour roleColour(const Palette& palette, const std::optional<sketch::SectionRole> role)
{
    if (!role)
    {
        return palette.noRoleLine;
    }
    const auto position = std::ranges::find(sketch::kSectionRoles, *role) - sketch::kSectionRoles.begin();
    return palette.roles.at(static_cast<std::size_t>(position));
}

} // namespace guitarcomposer::plugin
