// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/Section.h"

#include "engine/text/Characters.h"
#include "engine/text/Search.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <random>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>

namespace guitarcomposer::session
{
double Section::lengthBeats() const
{
    return startBeatsOf(slots.size());
}

double Section::startBeatsOf(const std::size_t index) const
{
    return std::ranges::fold_left(slots | std::views::take(index) |
                                      std::views::transform(&progression::ChordSlot::lengthBeats),
                                  0.0, std::plus{});
}

theory::Meter sectionMeter(const Section& section, const theory::Meter& songMeter)
{
    return section.meter.value_or(songMeter);
}

bool isValidSectionMeter(const theory::Meter& meter)
{
    const double longestSectionBeats =
        static_cast<double>(progression::kMaxBarsPerSection) * theory::barLengthInBeats(theory::kLongestBarSignature);
    return theory::isValid(meter) &&
           std::ranges::all_of(meter.changes, [longestSectionBeats](const theory::TimeSignature& change)
                               { return change.startBeats < longestSectionBeats; });
}

namespace
{

// Four device seed values keep two plugin instances from sharing an id sequence.
std::mt19937_64 seededGenerator()
{
    std::random_device device;
    std::seed_seq seed{device(), device(), device(), device()};
    return std::mt19937_64(seed);
}

} // namespace

SectionId newSectionId()
{
    thread_local auto generator = seededGenerator();
    std::uint64_t id = 0;
    while (id == 0)
    {
        id = generator();
    }
    return SectionId{id};
}

namespace
{

// Naming every member makes a new Section field fail to compile here, so equality can't miss it.
auto contentsOf(const Section& section)
{
    const auto& [id, name, role, moods, meter, slots, repeat] = section;
    return std::tie(name, role, moods, meter, slots, repeat);
}

} // namespace

bool Section::operator==(const Section& other) const
{
    return contentsOf(*this) == contentsOf(other);
}

void clearSection(Section& section)
{
    section = Section{.id = section.id, .name = std::move(section.name)};
}

bool isCleared(const Section& section)
{
    return section == Section{.name = section.name};
}

bool hasChords(const Section& section)
{
    return std::ranges::any_of(section.slots,
                               [](const progression::ChordSlot& slot) { return slot.chord.has_value(); });
}

bool hasEndings(const Section& section)
{
    return section.repeat && section.repeat->hasEndings();
}

bool isIncluded(const Section& section, const std::span<const SectionId> sections)
{
    return sections.empty() || std::ranges::contains(sections, section.id);
}

std::string sectionNameFrom(const std::string_view name)
{
    return std::string(text::trimmed(text::firstCharacters(text::trimmed(name), kMaxSectionNameLength)));
}

bool renameSection(Section& section, const std::string_view name)
{
    auto kept = sectionNameFrom(name);
    if (kept.empty())
    {
        return false;
    }
    section.name = std::move(kept);
    return true;
}

} // namespace guitarcomposer::session
