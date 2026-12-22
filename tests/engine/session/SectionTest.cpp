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
