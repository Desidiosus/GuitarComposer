// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ScaleText.h"

#include <algorithm>
#include <cctype>
#include <format>

namespace guitarcomposer::plugin
{
namespace
{

constexpr auto kNoMode = "–";

// A scale has at most 12 notes, so 21st and up don't come up.
const char* ordinalSuffix(const std::int32_t number)
{
    switch (number)
    {
    case 1:
        return "st";
    case 2:
        return "nd";
    case 3:
        return "rd";
    default:
        return "th";
    }
}

std::string ordinal(const std::int32_t number)
{
    return std::format("{}{}", number, ordinalSuffix(number));
}

bool hasOtherModes(const theory::ScaleType& type, const theory::Catalogue& catalogue)
{
    return std::ranges::any_of(catalogue.scales(), [&](const theory::ScaleType& other)
                               { return other.id != type.id && other.parent == type.parent; });
}

} // namespace

std::string modeLabel(const theory::ScaleType& type, const theory::Catalogue& catalogue)
{
    const auto* parent = catalogue.scale(type.parent);
    if (parent == nullptr || !hasOtherModes(type, catalogue))
    {
        return kNoMode;
    }
    return parent->name + " " + ordinal(type.mode);
}

std::string fitCount(const std::int32_t fitting, const std::int32_t total)
{
    if (total == 0)
    {
        return {};
    }
    return std::format("{} of {}", fitting, total);
}

std::string familyLabel(const std::string_view family)
{
    std::string label(family);
    std::ranges::replace(label, '-', ' ');
    if (!label.empty())
    {
        label.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(label.front())));
    }
    return label;
}

} // namespace guitarcomposer::plugin
