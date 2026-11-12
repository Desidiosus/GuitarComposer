// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Section.h"
#include "engine/theory/scales/Scale.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::sketch
{

inline constexpr std::size_t kMaxSections = 64;

/// "Section N" with the lowest N from 1 up that no section's name uses.
[[nodiscard]] std::string newSectionName(const std::vector<Section>& sections);

struct Sketch
{
    std::optional<theory::Scale> scale{};
    std::vector<Section> sections{Section{.name = newSectionName({})}};

    bool operator==(const Sketch&) const = default;
};

/// The section an edit added, removed or changed
struct ChangedSection
{
    SectionId id{};
    /// Its position after the edit, or before it when the edit removed it
    std::size_t index = 0;

    bool operator==(const ChangedSection&) const = default;
};

[[nodiscard]] std::optional<std::size_t> indexOf(const Sketch& sketch, SectionId id);
/// Only the first change is reported, which is all one edit makes.
[[nodiscard]] std::optional<ChangedSection> changedSection(const Sketch& before, const Sketch& after);

bool isFull(const Sketch& sketch);
std::optional<std::size_t> duplicateSection(Sketch& sketch, std::size_t index);
std::optional<std::size_t> addSection(Sketch& sketch);
bool deleteSection(Sketch& sketch, std::size_t index);

} // namespace guitarcomposer::sketch
