// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/RoleColours.h"

#include <algorithm>
#include <array>
#include <cstddef>

namespace guitarcomposer::plugin
{

namespace
{

const std::array kRoleColours{juce::Colour(0xff9b9db4), juce::Colour(0xff5cc8cf), juce::Colour(0xfff2e55a),
                              juce::Colour(0xffbb8fe0), juce::Colour(0xffa8dc6f), juce::Colour(0xfff07b3f),
                              juce::Colour(0xffe04848), juce::Colour(0xffe889c4), juce::Colour(0xff25b6ef)};
static_assert(kRoleColours.size() == sketch::kSectionRoles.size());

} // namespace

juce::Colour roleColour(const Palette& palette, const std::optional<sketch::SectionRole> role)
{
    if (!role)
    {
        return palette.noRoleLine;
    }
    const auto position = std::ranges::find(sketch::kSectionRoles, *role) - sketch::kSectionRoles.begin();
    return kRoleColours.at(static_cast<std::size_t>(position));
}

} // namespace guitarcomposer::plugin
