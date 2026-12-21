// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordSelection.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <optional>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;

namespace
{

using Indices = std::vector<std::size_t>;

constexpr std::size_t kFirst = 0;
constexpr std::size_t kSecond = 1;
constexpr std::size_t kThird = 2;
constexpr std::size_t kFourth = 3;
constexpr std::size_t kFifth = 4;
constexpr std::size_t kSectionSlots = 5;
constexpr std::size_t kShortenedSlots = 3;
const progression::ChordSlot kChordSlot{.chord = progression::Chord{}};
const progression::ChordSlot kRestSlot{};

} // namespace

TEST_CASE("ctrl click adds and removes chords anywhere", "[chord-selection]")
{
    ChordSelection selection;
    selection.toggle(kFirst);
    selection.toggle(kFourth);
    selection.toggle(kFirst);

    CHECK(selection.indices() == Indices{kFourth});
}

TEST_CASE("shift click selects every chord from the last clicked one", "[chord-selection]")
{
    ChordSelection selection;
    selection.selectOnly(kSecond);
    selection.extendTo(kFourth);
    CHECK(selection.indices() == Indices{kSecond, kThird, kFourth});

    selection.extendTo(kFirst);
    CHECK(selection.indices() == Indices{kFirst, kSecond});
}

TEST_CASE("shift extends from a ctrl clicked chord", "[chord-selection]")
{
    ChordSelection selection;
    selection.selectOnly(kFirst);
    selection.toggle(kFifth);
    selection.extendTo(kThird);

    CHECK(selection.indices() == Indices{kThird, kFourth, kFifth});
}

TEST_CASE("single is set only with one chord selected", "[chord-selection]")
{
    ChordSelection selection;
    CHECK_FALSE(selection.single().has_value());

    selection.selectOnly(kThird);
    CHECK(selection.single() == std::optional<std::size_t>{kThird});

    selection.toggle(kFirst);
    CHECK_FALSE(selection.single().has_value());
}

TEST_CASE("selection drops chords past the section end", "[chord-selection]")
{
    ChordSelection selection;
    selection.selectAll(kSectionSlots);
    selection.clampTo(kShortenedSlots);

    CHECK(selection.indices() == Indices{kFirst, kSecond, kThird});
    CHECK(selection.focus() == std::optional<std::size_t>{kThird});
}

TEST_CASE("shift click after the section shrinks extends from the old anchor", "[chord-selection]")
{
    ChordSelection selection;
    selection.selectAll(kSectionSlots);
    selection.clampTo(kShortenedSlots);
    selection.extendTo(kSecond);

    CHECK(selection.indices() == Indices{kFirst, kSecond});
}

TEST_CASE("a select mode picks how the selection changes", "[chord-selection]")
{
    ChordSelection selection;
    selection.select(kSecond, SelectMode::Only);
    selection.select(kFifth, SelectMode::Toggle);
    selection.select(kFourth, SelectMode::Extend);

    CHECK(selection.indices() == Indices{kFourth, kFifth});
}

TEST_CASE("adding chords keeps the ones already selected", "[chord-selection]")
{
    ChordSelection selection;
    selection.selectOnly(kFirst);
    selection.add(Indices{kSecond, kFourth});

    CHECK(selection.indices() == Indices{kFirst, kSecond, kFourth});
}

TEST_CASE("shift click extends from the first added chord", "[chord-selection]")
{
    ChordSelection selection;
    selection.selectOnly(kFirst);
    selection.add(Indices{kThird, kFourth});
    selection.extendTo(kFifth);

    CHECK(selection.indices() == Indices{kThird, kFourth, kFifth});
}

TEST_CASE("shift click extends from the old anchor when no chords are added", "[chord-selection]")
{
    ChordSelection selection;
    selection.selectOnly(kSecond);
    selection.add(Indices{});
    selection.extendTo(kThird);

    CHECK(selection.indices() == Indices{kSecond, kThird});
}

TEST_CASE("stepping to the next chord skips rests", "[chord-selection]")
{
    const std::vector slots{kChordSlot, kRestSlot, kRestSlot, kChordSlot};

    CHECK(nearestSlotWithChord(slots, kFirst, true) == kFourth);
    CHECK(nearestSlotWithChord(slots, kFourth, false) == kFirst);
}

TEST_CASE("stepping to the next chord stops at the first and last chord", "[chord-selection]")
{
    const std::vector slots{kRestSlot, kChordSlot, kChordSlot, kRestSlot};

    CHECK(nearestSlotWithChord(slots, kThird, true) == std::nullopt);
    CHECK(nearestSlotWithChord(slots, kSecond, false) == std::nullopt);
}
