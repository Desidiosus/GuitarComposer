// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/Section.h"

#include "SessionTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <string>

using namespace guitarcomposer;
using namespace guitarcomposer::session;
using namespace guitarcomposer::progression;
using namespace testdata;

TEST_CASE("the start past the last slot is the section length", "[section]")
{
    const Section section{.slots = {slot("Em", kCommonTimeBarBeats), slot("G", 2.0)}};

    CHECK(section.startBeatsOf(5) == section.lengthBeats());
}

TEST_CASE("clearing keeps only the name and id", "[section]")
{
    Section section{.name = "Verse",
                    .role = SectionRole::Verse,
                    .moods = {"dark"},
                    .meter = kCommonTime,
                    .slots = {slot("Em", kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats)},
                    .repeat = Repeat{.startSlot = 0, .bodySlotCount = 2, .passCount = 2}};
    REQUIRE_FALSE(isCleared(section));
    const auto id = section.id;

    clearSection(section);

    CHECK(section.id == id);
    CHECK(section == Section{.name = "Verse"});
    CHECK(isCleared(section));
}

TEST_CASE("renaming trims spaces", "[section]")
{
    Section section{.name = "Section 2"};

    CHECK(renameSection(section, "  Chorus "));
    CHECK(section.name == "Chorus");
}

TEST_CASE("renaming cuts a long name to the limit in characters", "[section]")
{
    std::string longName;
    for (std::size_t count = 0; count <= kMaxSectionNameLength; ++count)
    {
        longName += "é";
    }
    Section section{.name = "Verse"};

    CHECK(renameSection(section, longName));
    CHECK(section.name == longName.substr(0, longName.size() - std::string("é").size()));
}

TEST_CASE("a truncated name loses the spaces at its new end", "[section]")
{
    const auto name = std::string(kMaxSectionNameLength - 1, 'a') + "  b";

    CHECK(sectionNameFrom(name) == std::string(kMaxSectionNameLength - 1, 'a'));
}

TEST_CASE("an empty name keeps the old one", "[section]")
{
    Section section{.name = "Verse"};

    CHECK_FALSE(renameSection(section, "   "));
    CHECK(section.name == "Verse");
}

TEST_CASE("a chord is found after chords before it are added or removed", "[section]")
{
    const auto section = oneBarChords({"Em", "C", "G", "C"});
    const auto withoutFirst = oneBarChords({"C", "G", "C"});

    CHECK(slotAfterChange(section, withoutFirst, 1) == 0);
    CHECK(slotAfterChange(section, withoutFirst, 3) == 2);
    CHECK(slotAfterChange(withoutFirst, section, 0) == 1);
}

TEST_CASE("a chord is found when later chords change", "[section]")
{
    const auto section = oneBarChords({"C", "G", "C"});
    const auto changed = oneBarChords({"C", "D", "C"});

    CHECK(slotAfterChange(section, changed, 0) == 0);
    CHECK_FALSE(slotAfterChange(section, changed, 1));
    CHECK(slotAfterChange(section, changed, 2) == 2);
}

TEST_CASE("a chord is found after it moves", "[section]")
{
    const auto section = oneBarChords({"Em", "C", "G"});
    const auto moved = oneBarChords({"C", "G", "Em"});

    CHECK(slotAfterChange(section, moved, 0) == 2);
    CHECK(slotAfterChange(section, moved, 1) == 0);
}

TEST_CASE("a moved chord is not found when it appears twice afterwards", "[section]")
{
    const auto section = oneBarChords({"C", "Em"});
    const auto withAddedChords = oneBarChords({"Em", "C", "Em", "D"});

    CHECK(slotAfterChange(section, withAddedChords, 0) == 1);
    CHECK_FALSE(slotAfterChange(section, withAddedChords, 1));
}

TEST_CASE("a chord is found after a resize", "[section]")
{
    const auto section = oneBarChords({"C", "C"});
    const Section resized{.slots = {slot("C", kCommonTimeBarBeats), slot("C", 2.0)}};

    CHECK(slotAfterChange(section, resized, 1) == 1);
}

TEST_CASE("a chord is found when equal chords after it are added or removed", "[section]")
{
    const auto section = oneBarChords({"C", "G"});
    const auto withCopiedChords = oneBarChords({"C", "G", "C", "G"});

    CHECK(slotAfterChange(section, withCopiedChords, 1) == 1);
    CHECK(slotAfterChange(withCopiedChords, section, 1) == 1);
    CHECK_FALSE(slotAfterChange(withCopiedChords, section, 2));
}

TEST_CASE("a removed chord is not found in an equal chord beside it", "[section]")
{
    const auto section = oneBarChords({"C", "C"});
    const auto shorter = oneBarChords({"C"});

    CHECK_FALSE(slotAfterChange(section, shorter, 1));
}
