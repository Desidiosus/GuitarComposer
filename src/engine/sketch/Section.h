// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "engine/guitar/Shape.h"
#include "engine/theory/Chord.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::sketch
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

struct SketchChord
{
    theory::Chord identity;
    std::optional<guitar::Shape> shape{};

    bool operator==(const SketchChord&) const = default;
};

struct ChordSlot
{
    std::optional<SketchChord> chord{};
    double lengthBeats = 0.0;

    bool operator==(const ChordSlot&) const = default;
};

struct Section
{
    std::string name{};
    std::optional<SectionRole> role{};
    std::vector<std::string> moods{};
    // Counted from the section's start
    std::optional<analysis::Meter> meter{};
    std::vector<ChordSlot> slots{};

    [[nodiscard]] double lengthBeats() const;
    // An index past the last slot gives the section's length.
    [[nodiscard]] double startBeatsOf(std::size_t index) const;

    bool operator==(const Section&) const = default;
};

// `songMeter` counts from the section's start.
analysis::Meter sectionMeter(const Section& section, const analysis::Meter& songMeter);

void insertChord(Section& section, std::size_t index, SketchChord chord, const analysis::Meter& songMeter);
void insertNoChord(Section& section, std::size_t index, const analysis::Meter& songMeter);
void deleteSlot(Section& section, std::size_t index);
void moveSlot(Section& section, std::size_t from, std::size_t to);
void resizeSlot(Section& section, std::size_t index, double lengthBeats, double gridStepBeats);

} // namespace guitarcomposer::sketch
