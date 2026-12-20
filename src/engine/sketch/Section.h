// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"
#include "engine/math/FloatCompare.h"
#include "engine/sketch/SketchChord.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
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

inline constexpr std::array kSectionRoles{SectionRole::Intro,  SectionRole::Verse,     SectionRole::PreChorus,
                                          SectionRole::Chorus, SectionRole::Bridge,    SectionRole::Break,
                                          SectionRole::Solo,   SectionRole::Interlude, SectionRole::Outro};

struct ChordSlot
{
    std::optional<SketchChord> chord{};
    double lengthBeats = 0.0;

    bool operator==(const ChordSlot& other) const
    {
        return chord == other.chord && math::almostEqual(lengthBeats, other.lengthBeats);
    }
};

inline constexpr std::size_t kMaxSlotsPerSection = 64;
inline constexpr double kMaxSlotBeats = 256.0;
inline constexpr std::int32_t kMinPassCount = 2;
inline constexpr std::int32_t kMaxPassCount = 16;

struct Ending
{
    std::size_t slotCount = 1;
    /// Counted from 1
    std::set<std::int32_t> passes{};

    bool operator==(const Ending&) const = default;
};

struct Repeat
{
    std::size_t startSlot = 0;
    std::size_t bodySlotCount = 1;
    std::int32_t passCount = kMinPassCount;
    std::vector<Ending> endings{};

    [[nodiscard]] std::size_t bodyEnd() const;
    [[nodiscard]] std::size_t endingStart(std::size_t ending) const;
    [[nodiscard]] std::size_t endingEnd(std::size_t ending) const;
    /// Past the last ending
    [[nodiscard]] std::size_t end() const;
    [[nodiscard]] std::optional<std::size_t> endingHolding(std::int32_t pass) const;

    bool operator==(const Repeat&) const = default;
};

enum class SegmentSource : std::uint8_t
{
    PreviousSlot,
    NextSlot
};

struct InsertPoint
{
    std::size_t index = 0;
    SegmentSource segmentSource = SegmentSource::NextSlot;
};

inline constexpr std::size_t kMaxSectionNameLength = 40;

enum class SectionId : std::uint64_t
{
};

/// Random, so it can't clash with an id from a saved sketch. Never SectionId{}, which means no section.
[[nodiscard]] SectionId newSectionId();

struct Section
{
    /// Empty until the section is added to a sketch.
    SectionId id{};
    std::string name{};
    std::optional<SectionRole> role{};
    std::vector<std::string> moods{};
    /// Counted from the section's start
    std::optional<analysis::Meter> meter{};
    std::vector<ChordSlot> slots{};
    std::optional<Repeat> repeat{};

    [[nodiscard]] double lengthBeats() const;
    /// An index past the last slot gives the section's length.
    [[nodiscard]] double startBeatsOf(std::size_t index) const;

    /// Compares the contents, not the id, so a copy with a new id still equals its original.
    bool operator==(const Section& other) const;
};

/// \p songMeter counts from the section's start.
analysis::Meter sectionMeter(const Section& section, const analysis::Meter& songMeter);
/// \p songMeter counts from the section's start.
double oneBarAt(const Section& section, std::size_t index, const analysis::Meter& songMeter);

bool isValidSlotLength(double lengthBeats);
bool isValidSectionMeter(const analysis::Meter& meter);
bool isFull(const Section& section);
std::size_t freeSlots(const Section& section);
bool isRestAt(const Section& section, std::size_t index);
bool takingLeavesRest(const Section& section, std::size_t index);
/// A move adds a slot when it leaves a rest behind in a repeat ending.
bool canInsertSlotFrom(const Section& section, std::size_t from, bool copying);
std::size_t indexAfterTaking(const Section& section, std::size_t from, std::size_t index);
/// \p removed is sorted ascending.
std::size_t boundaryAfterRemoving(std::size_t boundary, std::span<const std::size_t> removed);
/// \p target is counted before \p movedSlots are taken out. \p movedSlots is sorted ascending.
/// The result is counted after \p movedSlots are taken out.
/// An insert there lands in the same part of the section as \p target.
InsertPoint insertPointForMove(const Section& section, std::span<const std::size_t> movedSlots, InsertPoint target);

bool insertChord(Section& section, std::size_t index, SketchChord chord, const analysis::Meter& songMeter,
                 SegmentSource segmentSource = SegmentSource::NextSlot);
bool insertNoChord(Section& section, std::size_t index, const analysis::Meter& songMeter,
                   SegmentSource segmentSource = SegmentSource::NextSlot);
/// Returns how many slots went in. The ones that don't fit are left out from the end.
std::size_t insertSlots(Section& section, std::size_t index, std::span<const ChordSlot> slots,
                        SegmentSource segmentSource = SegmentSource::NextSlot);
void deleteSlot(Section& section, std::size_t index);

struct SlotRange
{
    std::size_t first = 0;
    std::size_t count = 0;

    [[nodiscard]] std::size_t end() const { return first + count; }
    [[nodiscard]] bool contains(const std::size_t slot) const { return slot >= first && slot < end(); }

    bool operator==(const SlotRange&) const = default;
};

/// \p after is the last selected slot.
SlotRange pasteSlots(Section& section, std::optional<std::size_t> after, std::span<const ChordSlot> slots);

// The functions below take slot indices sorted ascending without duplicates. Out-of-range indices are ignored.
std::vector<ChordSlot> slotsAt(const Section& section, std::span<const std::size_t> indices);
void deleteSlots(Section& section, std::span<const std::size_t> indices);
/// Leaves rests of the same lengths. Cut slots at the end of the section after the repeat are removed.
void cutSlots(Section& section, std::span<const std::size_t> indices);
bool canScaleSlots(const Section& section, std::span<const std::size_t> indices, double factor, double shortestBeats);
void scaleSlots(Section& section, std::span<const std::size_t> indices, double factor);
/// \p to is a boundary counted before the move. Returns where the first slot lands.
std::optional<std::size_t> moveSlots(Section& section, std::span<const std::size_t> from, std::size_t to,
                                     SegmentSource segmentSource = SegmentSource::NextSlot);
/// The result is sorted ascending. The other slots of \p from leave a rest behind.
std::vector<std::size_t> slotsRemovedByMove(const Section& section, std::span<const std::size_t> from);
/// A move adds a slot for each rest it leaves behind.
bool canInsertSlotsFrom(const Section& section, std::span<const std::size_t> from, bool copying);
/// \p to is a boundary counted before the copy. Returns where the first copy lands.
std::optional<std::size_t> copySlots(Section& section, std::span<const std::size_t> from, std::size_t to,
                                     SegmentSource segmentSource = SegmentSource::NextSlot);

bool moveSlot(Section& section, std::size_t from, std::size_t to,
              SegmentSource segmentSource = SegmentSource::NextSlot);
/// \p to is the boundary the copy goes before, counted before the copy is made.
bool copySlot(Section& section, std::size_t from, std::size_t to,
              SegmentSource segmentSource = SegmentSource::NextSlot);
/// Returns where the replaced slot ends up.
std::optional<std::size_t> moveSlotOnto(Section& section, std::size_t from, std::size_t to);
bool copySlotOnto(Section& section, std::size_t from, std::size_t to);
bool replaceChord(Section& section, std::size_t index, std::optional<SketchChord> chord);
void resizeSlot(Section& section, std::size_t index, double lengthBeats, double gridStepBeats);
void moveSlotStart(Section& section, std::size_t index, double startBeats, double gridStepBeats);

void clearSection(Section& section);
[[nodiscard]] bool isCleared(const Section& section);
[[nodiscard]] bool hasChords(const Section& section);
/// Empty \p sections means every section.
[[nodiscard]] bool isChosen(const Section& section, std::span<const SectionId> sections);
[[nodiscard]] std::string sectionNameFrom(std::string_view name);
/// A name that is empty after trimming leaves the section unchanged and returns false.
bool renameSection(Section& section, std::string_view name);

} // namespace guitarcomposer::sketch
