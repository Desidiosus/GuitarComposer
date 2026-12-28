// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/CommonShapes.h"
#include "engine/guitar/instrument/Profile.h"
#include "engine/guitar/shapes/Fingering.h"
#include "engine/guitar/shapes/Shape.h"
#include "engine/guitar/shapes/ShapeLibrary.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/chords/Chord.h"
#include "engine/theory/chords/ChordGroups.h"
#include "engine/theory/chords/ChordTones.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace guitarcomposer::guitar
{

enum class ShapeCategory : std::uint8_t
{
    Common,
    Open,
    Movable,
    Generated
};

struct LibraryContext
{
    const theory::Catalogue* catalogue = nullptr;
    const ShapeLibrary* library = nullptr;
    Profile profile;
    theory::DisplayOptions options;

    bool operator==(const LibraryContext&) const = default;
};

std::string chordNameText(const theory::Chord& chord, const LibraryContext& context);

struct LibraryEntry
{
    Shape shape;
    Fingering fingering;
    ShapeCategory category = ShapeCategory::Common;
    double difficulty = 0.0;
    std::optional<theory::Chord> chord;
    const theory::ChordQuality* quality = nullptr;
    std::string name;
    std::string nameUnderCapo;
};

/// \p shape has no open strings. Returns 'C', 'A', 'G', 'E' or 'D', or nothing when no family puts the root on
/// \p rootString.
std::optional<char> cagedFamily(const Shape& shape, std::int32_t rootString);

std::optional<char> cagedFamilyForRoot(const Shape& shape, std::int32_t rootPitchClass, const LibraryContext& context);

Fingering fingeringFor(const Shape& shape, const ShapeId& id, const ShapeLibrary& library);

std::vector<LibraryEntry> libraryEntries(const LibraryContext& context, const CommonShapeList& common);

struct KnownCounts
{
    std::int32_t open = 0;
    std::int32_t movable = 0;

    bool operator==(const KnownCounts&) const = default;
};

KnownCounts countKnown(const KnownShapes& known, const Tuning& tuning);

enum class ShowFilter : std::uint8_t
{
    All,
    Common,
    Open,
    Movable
};

enum class NeckPosition : std::uint8_t
{
    Any,
    Open,
    FirstFrets,
    MiddleFrets,
    HighFrets
};

enum class KnownFilter : std::uint8_t
{
    All,
    Known,
    NotKnown
};

struct LibraryFilter
{
    std::string search = {};
    ShowFilter show = ShowFilter::All;
    std::optional<std::int32_t> rootPitchClass = {};
    theory::ChordGroupSet chordGroups = {};
    NeckPosition position = NeckPosition::Any;
    KnownFilter known = KnownFilter::All;

    bool operator==(const LibraryFilter&) const = default;
};

/// The lowest move inside \p position for a movable entry, and 0 for any other entry.
std::optional<std::int32_t> moveForEntry(const LibraryEntry& entry, const theory::ChordTones& tones,
                                         NeckPosition position, const LibraryContext& context);

bool isBuiltOnRootAfterMove(const LibraryEntry& entry, std::int32_t distance, std::int32_t rootPitchClass);

struct LibraryCard
{
    Shape shape;
    Fingering fingering;
    ShapeCategory category = ShapeCategory::Common;
    std::string name;
    /// Empty without a capo, and for a shape that can move to any root.
    std::string nameUnderCapo;
    std::vector<std::int32_t> rootStrings;
    /// A movable shape moved to a real fret.
    bool moved = false;
    bool known = false;
};

bool canMoveToAnyRoot(const LibraryCard& card);

std::optional<theory::Chord> searchedChord(std::string_view search);

bool playsChord(const Shape& shape, const theory::Chord& chord, const LibraryContext& context);

std::vector<LibraryEntry> generatedEntries(const theory::Chord& chord, const LibraryContext& context);

std::vector<LibraryCard> libraryCards(std::span<const LibraryEntry> listed, std::span<const LibraryEntry> generated,
                                      const LibraryFilter& filter, const KnownShapes& known,
                                      const LibraryContext& context);

} // namespace guitarcomposer::guitar
