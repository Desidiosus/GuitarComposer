// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/Import.h"

#include "SessionTestData.h"
#include "engine/progression/Slots.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::session;
using namespace guitarcomposer::progression;
using namespace testdata;

namespace
{

constexpr double kQuarterGrid = 1.0;

ImportedChord timed(const std::string_view symbol, const double start, const double end)
{
    return {.startBeats = start, .lengthBeats = end - start, .chord = chordNamed(symbol)};
}

std::vector<ChordSlot> slotsOf(const std::vector<ImportedChord>& chords, const theory::Meter& meter = {})
{
    return slotsFrom(chords, kQuarterGrid, meter);
}

std::vector<ChordSlot> twoSlots()
{
    return {slot("A", kCommonTimeBarBeats), slot("B", kCommonTimeBarBeats)};
}

} // namespace

TEST_CASE("chords on the grid keep their timing", "[import]")
{
    CHECK(slotsOf({timed("C", 0.0, 4.0), timed("G", 4.0, 8.0)}) ==
          std::vector<ChordSlot>{slot("C", 4.0), slot("G", 4.0)});
}

TEST_CASE("chord starts and ends snap to the grid", "[import]")
{
    CHECK(slotsOf({timed("C", 0.1, 3.9), timed("G", 4.2, 7.8)}) ==
          std::vector<ChordSlot>{slot("C", 4.0), slot("G", 4.0)});
}

TEST_CASE("a chord played again stays one slot", "[import]")
{
    CHECK(slotsOf({timed("C", 0.0, 1.0), timed("C", 1.0, 2.0), timed("C", 2.0, 4.0), timed("G", 4.0, 8.0)}) ==
          std::vector<ChordSlot>{slot("C", 4.0), slot("G", 4.0)});
}

TEST_CASE("a short chord played again keeps going through its gaps", "[import]")
{
    CHECK(slotsOf({timed("C", 0.0, 1.0), timed("C", 2.0, 3.0), timed("G", 4.0, 8.0)}) ==
          std::vector<ChordSlot>{slot("C", 4.0), slot("G", 4.0)});
}

TEST_CASE("a gap inside a bar extends the chord before it", "[import]")
{
    CHECK(slotsOf({timed("C", 0.0, 2.0), timed("G", 4.0, 8.0)}) ==
          std::vector<ChordSlot>{slot("C", 4.0), slot("G", 4.0)});
}

TEST_CASE("a whole empty bar becomes a rest", "[import]")
{
    CHECK(slotsOf({timed("C", 0.0, 2.0), timed("G", 8.0, 12.0)}) ==
          std::vector<ChordSlot>{slot("C", 4.0), noChord(4.0), slot("G", 4.0)});
}

TEST_CASE("a rest lasts until a chord starting inside a bar", "[import]")
{
    CHECK(slotsOf({timed("C", 0.0, 2.0), timed("G", 10.0, 12.0)}) ==
          std::vector<ChordSlot>{slot("C", 4.0), noChord(6.0), slot("G", 2.0)});
}

TEST_CASE("the same chord after a rest bar starts a new slot", "[import]")
{
    CHECK(slotsOf({timed("C", 0.0, 4.0), timed("C", 8.0, 12.0)}) ==
          std::vector<ChordSlot>{slot("C", 4.0), noChord(4.0), slot("C", 4.0)});
}

TEST_CASE("rest bars follow the file meter", "[import]")
{
    const theory::Meter threeFour{.changes = {{.startBeats = 0.0, .numerator = 3, .denominator = 4}}};

    CHECK(slotsOf({timed("C", 0.0, 1.0), timed("G", 6.0, 9.0)}, threeFour) ==
          std::vector<ChordSlot>{slot("C", 3.0), noChord(3.0), slot("G", 3.0)});
}

TEST_CASE("an overlapping chord ends where the next one starts", "[import]")
{
    CHECK(slotsOf({timed("C", 0.0, 6.0), timed("G", 4.0, 8.0)}) ==
          std::vector<ChordSlot>{slot("C", 4.0), slot("G", 4.0)});
}

TEST_CASE("a gap before the first chord becomes a rest", "[import]")
{
    CHECK(slotsOf({timed("C", 2.0, 4.0)}) == std::vector<ChordSlot>{noChord(2.0), slot("C", 2.0)});
}

TEST_CASE("a chord snapped to nothing is left out", "[import]")
{
    CHECK(slotsOf({timed("C", 0.0, 0.2), timed("G", 0.3, 4.0)}) == std::vector<ChordSlot>{slot("G", 4.0)});
}

TEST_CASE("a chord longer than a slot can be is shortened", "[import]")
{
    CHECK(slotsOf({timed("C", 0.0, kMaxSlotBeats + 44.0)}) == std::vector<ChordSlot>{slot("C", kMaxSlotBeats)});
}

TEST_CASE("inserted slots go in at the index in order", "[import]")
{
    auto section = fourChords();

    CHECK(insertSlots(section, 1, twoSlots(), kCommonTime) == 2);
    REQUIRE(section.slots.size() == 6);
    CHECK(section.slots[1] == slot("A", kCommonTimeBarBeats));
    CHECK(section.slots[2] == slot("B", kCommonTimeBarBeats));
    CHECK(section.slots[3] == slot("C", kCommonTimeBarBeats));
}

TEST_CASE("slots inserted inside a repeat body grow the body", "[import]")
{
    auto section = withRepeat(fourChords(), Repeat{.startSlot = 1, .bodySlotCount = 2, .passCount = 2});

    insertSlots(section, 2, twoSlots(), kCommonTime);

    REQUIRE(section.repeat.has_value());
    CHECK(section.repeat->bodySlotCount == 4);
}

TEST_CASE("only the slots that fit are inserted", "[import]")
{
    auto section = fullSection();
    section.slots.pop_back();

    CHECK(insertSlots(section, 0, std::vector<ChordSlot>{slot("A", 1.0), slot("B", 1.0), slot("D", 1.0)},
                      kCommonTime) == 1);
    CHECK(section.slots.front() == slot("A", 1.0));
    CHECK(isFull(section, kCommonTime));
}
