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

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace guitarcomposer::guitar
{

enum class CardSection : std::uint8_t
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

struct Grip
{
    Shape shape;
    Fingering fingering;
    CardSection section = CardSection::Common;
    double difficulty = 0.0;
    std::optional<theory::Chord> chord;
    const theory::ChordQuality* quality = nullptr;
    std::string name;
};

/// The CAGED family ('C', 'A', 'G', 'E' or 'D') of a grip without open strings whose root
/// sounds on \p rootString, or nothing when the root sits where no family puts it.
std::optional<char> cagedFamily(const Shape& grip, std::int32_t rootString);

std::vector<Grip> libraryGrips(const LibraryContext& context, const CommonShapeList& common);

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
    NotYet
};

struct LibraryFilter
{
    std::string search = {};
    ShowFilter show = ShowFilter::All;
    std::optional<std::int32_t> rootPitchClass = {};
    theory::ChordGroupSet chordGroups = theory::ChordGroupSet::all();
    NeckPosition position = NeckPosition::Any;
    KnownFilter known = KnownFilter::All;

    bool operator==(const LibraryFilter&) const = default;
};

struct LibraryCard
{
    Shape shape;
    Fingering fingering;
    CardSection section = CardSection::Common;
    std::string name;
    std::vector<std::int32_t> rootStrings;
    /// A movable grip moved to a real fret.
    bool placed = false;
    bool known = false;
};

bool movesFreely(const LibraryCard& card);

std::optional<theory::Chord> searchedChord(std::string_view search, const theory::DisplayOptions& options);

bool playsChord(const Shape& shape, const theory::Chord& chord, const LibraryContext& context);

std::vector<Grip> generatedGrips(const theory::Chord& chord, const LibraryContext& context);

std::vector<LibraryCard> libraryCards(std::span<const Grip> listed, std::span<const Grip> generated,
                                      const LibraryFilter& filter, const KnownShapes& known,
                                      const LibraryContext& context);

} // namespace guitarcomposer::guitar
