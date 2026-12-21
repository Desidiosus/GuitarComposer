// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/NoteEvent.h"
#include "engine/progression/Chord.h"
#include "engine/session/Section.h"
#include "engine/theory/scales/Scale.h"

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace guitarcomposer::session
{

inline constexpr std::size_t kMaxSections = 64;

[[nodiscard]] std::string newSectionName(const std::vector<Section>& sections);

/// A default session's section has no id. Start an edited session from session::newSession().
struct Session
{
    std::optional<theory::Scale> scale{};
    std::vector<Section> sections{Section{.name = newSectionName({})}};
    std::vector<analysis::NoteEvent> recordedNotes{};

    bool operator==(const Session&) const = default;
};

[[nodiscard]] Session newSession();

struct ChangedSection
{
    SectionId id{};
    /// Its position after the edit, or before it when the edit removed it
    std::size_t index = 0;

    bool operator==(const ChangedSection&) const = default;
};

[[nodiscard]] std::optional<std::size_t> indexOf(const Session& session, SectionId id);
/// Reports only the first changed section.
[[nodiscard]] std::optional<ChangedSection> changedSection(const Session& before, const Session& after);

/// Empty \p sections means every section.
[[nodiscard]] std::vector<progression::Chord> chordsIn(const Session& session, std::span<const SectionId> sections);

bool isFull(const Session& session);
std::optional<std::size_t> duplicateSection(Session& session, std::size_t index);
std::optional<std::size_t> addSection(Session& session);
/// A name already in use gets the next free number, as a duplicate does.
std::optional<std::size_t> addSection(Session& session, Section section);
bool deleteSection(Session& session, std::size_t index);

} // namespace guitarcomposer::session
