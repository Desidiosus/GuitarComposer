// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/ChordSlot.h"
#include "engine/theory/time/Meter.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace guitarcomposer::session
{

enum class SectionRole : std::uint8_t
{
    Intro,
    Verse,
    PreChorus,
    Chorus,
    Bridge,
    Break,
    Solo,
    Interlude,
    Outro
};

inline constexpr std::array kSectionRoles{SectionRole::Intro,  SectionRole::Verse,     SectionRole::PreChorus,
                                          SectionRole::Chorus, SectionRole::Bridge,    SectionRole::Break,
                                          SectionRole::Solo,   SectionRole::Interlude, SectionRole::Outro};

inline constexpr std::size_t kMaxSectionNameLength = 40;

enum class SectionId : std::uint64_t
{
};

/// Random, so it can't conflict with an id from a saved session. Never SectionId{}, which means no section.
[[nodiscard]] SectionId newSectionId();

struct Section
{
    /// Empty until the section is added to a session.
    SectionId id{};
    std::string name{};
    std::optional<SectionRole> role{};
    std::vector<std::string> moods{};
    /// Counted from the section's start
    std::optional<theory::Meter> meter{};
    std::vector<progression::ChordSlot> slots{};
    std::optional<progression::Repeat> repeat{};

    [[nodiscard]] double lengthBeats() const;
    /// An index past the last slot gives the section's length.
    [[nodiscard]] double startBeatsOf(std::size_t index) const;

    /// Compares the contents, not the id, so a copy with a new id still equals its original.
    bool operator==(const Section& other) const;
};

/// \p songMeter counts from the section's start.
theory::Meter sectionMeter(const Section& section, const theory::Meter& songMeter);
bool isValidSectionMeter(const theory::Meter& meter);

void clearSection(Section& section);
[[nodiscard]] bool isCleared(const Section& section);
[[nodiscard]] bool hasChords(const Section& section);
[[nodiscard]] bool hasEndings(const Section& section);
/// Equal chords can't always be told apart, so the result can be another equal chord or empty.
[[nodiscard]] std::optional<std::size_t> slotAfterChange(const Section& before, const Section& after, std::size_t slot);
/// Empty \p sections means every section.
[[nodiscard]] bool isIncluded(const Section& section, std::span<const SectionId> sections);
[[nodiscard]] std::string sectionNameFrom(std::string_view name);
/// A name that is empty after trimming leaves the section unchanged and returns false.
bool renameSection(Section& section, std::string_view name);

} // namespace guitarcomposer::session
