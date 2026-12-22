// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/RoleButton.h"

#include "plugin/ui/Theme.h"
#include "plugin/ui/chords/RoleColours.h"

#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

using session::SectionRole;

juce::String roleName(const SectionRole role)
{
    switch (role)
    {
    case SectionRole::Intro:
        return "Intro";
    case SectionRole::Verse:
        return "Verse";
    case SectionRole::PreChorus:
        return "Pre-chorus";
    case SectionRole::Chorus:
        return "Chorus";
    case SectionRole::Bridge:
        return "Bridge";
    case SectionRole::Break:
        return "Break";
    case SectionRole::Solo:
        return "Solo";
    case SectionRole::Interlude:
        return "Interlude";
    case SectionRole::Outro:
        return "Outro";
    }
    return {};
}

} // namespace

std::vector<RoleButton::Entry> roleEntries()
{
    std::vector<RoleButton::Entry> entries{
        {.value = std::nullopt, .option = {.label = "None", .swatch = {}, .separatorAfter = true}}};
    for (const auto role : session::kSectionRoles)
    {
        entries.push_back({.value = role,
                           .option = {.label = roleName(role),
                                      .swatch = [role](const juce::Component& component)
                                      { return roleColour(paletteOf(component), role); },
                                      .separatorAfter = false}});
    }
    return entries;
}

} // namespace guitarcomposer::plugin
