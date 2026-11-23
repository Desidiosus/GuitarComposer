// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Section.h"
#include "engine/sketch/SketchChord.h"
#include "engine/theory/scales/Scale.h"

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace guitarcomposer::sketch
{

inline constexpr std::size_t kMaxSections = 64;

[[nodiscard]] std::string newSectionName(const std::vector<Section>& sections);

/// A default sketch's section has no id. Start an edited sketch from sketch::newSketch().
struct Sketch
{
    std::optional<theory::Scale> scale{};
    std::vector<Section> sections{Section{.name = newSectionName({})}};

    bool operator==(const Sketch&) const = default;
};

[[nodiscard]] Sketch newSketch();

struct ChangedSection
{
    SectionId id{};
    /// Its position after the edit, or before it when the edit removed it
    std::size_t index = 0;

    bool operator==(const ChangedSection&) const = default;
};

[[nodiscard]] std::optional<std::size_t> indexOf(const Sketch& sketch, SectionId id);
/// Reports only the first changed section.
[[nodiscard]] std::optional<ChangedSection> changedSection(const Sketch& before, const Sketch& after);

/// Empty \p sections means every section.
[[nodiscard]] std::vector<SketchChord> chordsIn(const Sketch& sketch, std::span<const SectionId> sections);

bool isFull(const Sketch& sketch);
std::optional<std::size_t> duplicateSection(Sketch& sketch, std::size_t index);
std::optional<std::size_t> addSection(Sketch& sketch);
/// A name already in use gets the next free number, as a duplicate does.
std::optional<std::size_t> addSection(Sketch& sketch, Section section);
bool deleteSection(Sketch& sketch, std::size_t index);

} // namespace guitarcomposer::sketch
