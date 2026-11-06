// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Sketch.h"

#include "engine/text/Characters.h"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace guitarcomposer::sketch
{
namespace
{

constexpr std::int64_t kFirstDuplicateNumber = 2;

struct NumberedName
{
    std::string_view base;
    std::optional<std::int32_t> number{};
};

std::optional<std::int32_t> numberFrom(const std::string_view digits)
{
    std::int32_t number = 0;
    if (!std::ranges::all_of(digits, text::isDigit) ||
        std::from_chars(digits.data(), digits.data() + digits.size(), number).ec != std::errc{})
    {
        return std::nullopt;
    }
    return number;
}

NumberedName splitNumber(const std::string_view name)
{
    const auto space = name.rfind(' ');
    const auto [base, digits] = space == std::string_view::npos
                                    ? std::pair{std::string_view{}, name}
                                    : std::pair{name.substr(0, space), name.substr(space + 1)};
    if (const auto number = numberFrom(digits))
    {
        return {.base = base, .number = number};
    }
    return {.base = name};
}

std::string numbered(const std::string_view base, const std::int64_t number)
{
    if (base.empty())
    {
        return std::to_string(number);
    }
    return std::string(base) + " " + std::to_string(number);
}

std::string duplicateName(const std::vector<Section>& sections, const std::string_view name)
{
    const auto [base, originalNumber] = splitNumber(name);
    std::int64_t number = originalNumber ? std::int64_t{*originalNumber} + 1 : kFirstDuplicateNumber;
    while (std::ranges::contains(sections, numbered(base, number), &Section::name))
    {
        ++number;
    }
    return numbered(base, number);
}

} // namespace

bool isFull(const Sketch& sketch)
{
    return sketch.sections.size() >= kMaxSections;
}

std::optional<std::size_t> duplicateSection(Sketch& sketch, const std::size_t index)
{
    if (index >= sketch.sections.size() || isFull(sketch))
    {
        return std::nullopt;
    }
    Section copy = sketch.sections[index];
    copy.name = duplicateName(sketch.sections, copy.name);
    const std::size_t copyIndex = index + 1;
    sketch.sections.insert(sketch.sections.begin() + static_cast<std::ptrdiff_t>(copyIndex), std::move(copy));
    return copyIndex;
}

} // namespace guitarcomposer::sketch
