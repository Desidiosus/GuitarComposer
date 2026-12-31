// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/Session.h"

#include "engine/session/Section.h"
#include "engine/text/Characters.h"
#include "engine/text/Number.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace guitarcomposer::session
{
namespace
{

constexpr std::int64_t kFirstDuplicateNumber = 2;
constexpr std::int64_t kFirstNewSectionNumber = 1;
constexpr std::string_view kNewSectionName = "Section";

struct NumberedName
{
    std::string_view base;
    std::optional<std::int32_t> number{};
};

std::optional<std::int32_t> numberFrom(const std::string_view digits)
{
    if (!std::ranges::all_of(digits, text::isDigit))
    {
        return std::nullopt;
    }
    return text::parseNumber<std::int32_t>(digits);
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
    const auto suffix = std::to_string(number);
    if (base.empty())
    {
        return suffix;
    }
    const auto maxBaseLength = kMaxSectionNameLength - suffix.size() - 1;
    return sectionNameFrom(text::firstCharacters(base, maxBaseLength)) + " " + suffix;
}

std::string firstFreeName(const std::vector<Section>& sections, const std::string_view base, std::int64_t number)
{
    while (std::ranges::contains(sections, numbered(base, number), &Section::name))
    {
        ++number;
    }
    return numbered(base, number);
}

std::string duplicateName(const std::vector<Section>& sections, const std::string_view name)
{
    const auto [base, originalNumber] = splitNumber(name);
    return firstFreeName(sections, base, originalNumber ? std::int64_t{*originalNumber} + 1 : kFirstDuplicateNumber);
}

} // namespace

std::string newSectionName(const std::vector<Section>& sections)
{
    return firstFreeName(sections, kNewSectionName, kFirstNewSectionNumber);
}

std::optional<std::size_t> indexOf(const Session& session, const SectionId id)
{
    const auto found = std::ranges::find(session.sections, id, &Section::id);
    if (found == session.sections.end())
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(found - session.sections.begin());
}

const Section& existingSection(const Session& session, const SectionId id)
{
    return session.sections[*indexOf(session, id)];
}

std::optional<ChangedSection> changedSection(const Session& before, const Session& after)
{
    for (std::size_t index = 0; index < after.sections.size(); ++index)
    {
        const auto& section = after.sections[index];
        if (const auto previous = indexOf(before, section.id); !previous || before.sections[*previous] != section)
        {
            return ChangedSection{.id = section.id, .index = index};
        }
    }
    for (std::size_t index = 0; index < before.sections.size(); ++index)
    {
        if (const auto id = before.sections[index].id; !indexOf(after, id))
        {
            return ChangedSection{.id = id, .index = index};
        }
    }
    return std::nullopt;
}

bool isFull(const Session& session)
{
    return session.sections.size() >= kMaxSections;
}

Session newSession()
{
    Session session;
    session.sections.front().id = newSectionId();
    return session;
}

std::optional<std::size_t> duplicateSection(Session& session, const std::size_t index)
{
    if (index >= session.sections.size() || isFull(session))
    {
        return std::nullopt;
    }
    Section copy = session.sections[index];
    copy.id = newSectionId();
    copy.name = duplicateName(session.sections, copy.name);
    const std::size_t copyIndex = index + 1;
    session.sections.insert(session.sections.begin() + static_cast<std::ptrdiff_t>(copyIndex), std::move(copy));
    return copyIndex;
}

std::optional<std::size_t> addSection(Session& session)
{
    return addSection(session, Section{.name = newSectionName(session.sections)});
}

std::optional<std::size_t> addSection(Session& session, Section section)
{
    if (isFull(session))
    {
        return std::nullopt;
    }
    section.id = newSectionId();
    if (std::ranges::contains(session.sections, section.name, &Section::name))
    {
        section.name = duplicateName(session.sections, section.name);
    }
    session.sections.push_back(std::move(section));
    return session.sections.size() - 1;
}

std::vector<progression::Chord> chordsIn(const Session& session, const std::span<const SectionId> sections)
{
    std::vector<progression::Chord> chords;
    for (const auto& section : session.sections)
    {
        if (!isIncluded(section, sections))
        {
            continue;
        }
        for (const auto& slot : section.slots)
        {
            if (slot.chord)
            {
                chords.push_back(*slot.chord);
            }
        }
    }
    return chords;
}

bool deleteSection(Session& session, const std::size_t index)
{
    if (index >= session.sections.size() || session.sections.size() == 1)
    {
        return false;
    }
    session.sections.erase(session.sections.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}

} // namespace guitarcomposer::session
