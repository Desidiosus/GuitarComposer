// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/Session.h"

#include "SessionTestData.h"

#include <array>
#include <catch2/catch_test_macros.hpp>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::session;
using namespace testdata;

namespace
{

Session sessionOf(std::vector<Section> sections)
{
    return withSectionIds(
        {.scale = key(theory::Letter::E, theory::kNatural, "aeolian"), .sections = std::move(sections)});
}

std::vector<std::string> namesOf(const Session& session)
{
    return session.sections | std::views::transform(&Section::name) | std::ranges::to<std::vector>();
}

} // namespace

TEST_CASE("a duplicate is a numbered copy right after the original", "[session]")
{
    const Section verse{.name = "Verse", .role = SectionRole::Verse, .moods = {"dark"}, .slots = {slot("Em", 4.0)}};
    auto session = sessionOf({{.name = "Intro"}, verse, {.name = "Chorus"}});

    const auto copyIndex = duplicateSection(session, 1);

    REQUIRE(copyIndex == 2);
    CHECK(namesOf(session) == std::vector<std::string>{"Intro", "Verse", "Verse 2", "Chorus"});
    auto copy = session.sections[*copyIndex];
    CHECK(copy.id != session.sections[1].id);
    copy.name = verse.name;
    CHECK(copy == verse);
}

TEST_CASE("a duplicate of a longest name stays within the limit", "[session]")
{
    const std::string longest(kMaxSectionNameLength, 'a');
    auto session = sessionOf({{.name = longest}});

    duplicateSection(session, 0);

    CHECK(session.sections[1].name == std::string(kMaxSectionNameLength - 2, 'a') + " 2");
}

TEST_CASE("a duplicate name truncated at a space keeps one space", "[session]")
{
    const std::string word(kMaxSectionNameLength - 3, 'a');
    auto session = sessionOf({{.name = word + " xy"}});

    duplicateSection(session, 0);

    CHECK(session.sections[1].name == word + " 2");
}

TEST_CASE("a duplicate skips numbers already in use", "[session]")
{
    auto session = sessionOf({{.name = "Verse"}, {.name = "Verse 2"}});

    duplicateSection(session, 1);
    duplicateSection(session, 0);

    CHECK(namesOf(session) == std::vector<std::string>{"Verse", "Verse 4", "Verse 2", "Verse 3"});
}

TEST_CASE("a duplicate counts up from the original's number", "[session]")
{
    auto session = sessionOf({{.name = "Verse 5"}, {.name = "Take 2"}, {.name = "Take 3"}});

    duplicateSection(session, 0);
    duplicateSection(session, 2);

    CHECK(namesOf(session) == std::vector<std::string>{"Verse 5", "Verse 6", "Take 2", "Take 4", "Take 3"});
}

TEST_CASE("a name that is only a number counts up like a numbered name", "[session]")
{
    auto session = sessionOf({{.name = "7"}, {.name = ""}});

    duplicateSection(session, 0);
    duplicateSection(session, 2);

    CHECK(namesOf(session) == std::vector<std::string>{"7", "8", "", "2"});
}

TEST_CASE("duplicating a missing section changes nothing", "[session]")
{
    const auto original = sessionOf({{.name = "Verse"}});
    auto session = original;

    CHECK_FALSE(duplicateSection(session, 1).has_value());
    CHECK(session == original);
}

TEST_CASE("a new session has no scale and one empty section 1", "[session]")
{
    const Session session;

    CHECK_FALSE(session.scale.has_value());
    REQUIRE(session.sections.size() == 1);
    CHECK(session.sections.front() == Section{.name = "Section 1"});
}

TEST_CASE("a new section takes the lowest free number", "[session]")
{
    auto session = sessionOf({{.name = "Section 1"}, {.name = "Verse"}, {.name = "Section 3"}});

    CHECK(addSection(session) == 3);
    CHECK(namesOf(session) == std::vector<std::string>{"Section 1", "Verse", "Section 3", "Section 2"});
}

TEST_CASE("a new section is empty and goes last", "[session]")
{
    auto session = sessionOf({{.name = "Verse", .slots = {slot("Em", 4.0)}}});

    addSection(session);

    REQUIRE(session.sections.size() == 2);
    CHECK(isCleared(session.sections.back()));
}

TEST_CASE("adding to a full session changes nothing", "[session]")
{
    auto session = sessionOf(std::vector(kMaxSections, Section{.name = "Verse"}));
    const auto original = session;

    CHECK_FALSE(addSection(session).has_value());
    CHECK(session == original);
}

TEST_CASE("deleting removes only that section", "[session]")
{
    auto session = sessionOf({{.name = "Intro"}, {.name = "Verse"}, {.name = "Chorus"}});

    CHECK(deleteSection(session, 1));
    CHECK(namesOf(session) == std::vector<std::string>{"Intro", "Chorus"});
}

TEST_CASE("the last section can't be deleted", "[session]")
{
    auto session = sessionOf({{.name = "Verse"}});
    const auto original = session;

    CHECK_FALSE(deleteSection(session, 0));
    CHECK(session == original);
}

TEST_CASE("deleting a missing section changes nothing", "[session]")
{
    auto session = sessionOf({{.name = "Verse"}, {.name = "Chorus"}});
    const auto original = session;

    CHECK_FALSE(deleteSection(session, 5));
    CHECK(session == original);
}

TEST_CASE("duplicating in a full session changes nothing", "[session]")
{
    auto session = sessionOf(std::vector(kMaxSections, Section{.name = "Verse"}));
    const auto original = session;

    CHECK(isFull(session));
    CHECK_FALSE(duplicateSection(session, 0).has_value());
    CHECK(session == original);
}

TEST_CASE("an edit inside a section reports that section", "[session]")
{
    const auto before = sessionOf({{.name = "Intro"}, {.name = "Verse"}});
    auto after = before;
    after.sections[1].role = SectionRole::Verse;

    CHECK(changedSection(before, after) == ChangedSection{.id = before.sections[1].id, .index = 1});
}

TEST_CASE("an added section is reported where it was added", "[session]")
{
    const auto before = sessionOf({{.name = "Intro"}, {.name = "Chorus"}});
    auto after = before;
    duplicateSection(after, 0);

    CHECK(changedSection(before, after) == ChangedSection{.id = after.sections[1].id, .index = 1});
}

TEST_CASE("a removed section is reported where it was", "[session]")
{
    const auto before = sessionOf({{.name = "Intro"}, {.name = "Verse"}, {.name = "Chorus"}});
    auto after = before;
    deleteSection(after, 1);

    CHECK(changedSection(before, after) == ChangedSection{.id = before.sections[1].id, .index = 1});
}

TEST_CASE("a key change reports no section", "[session]")
{
    const auto before = sessionOf({{.name = "Intro"}});
    auto after = before;
    after.scale.reset();

    CHECK_FALSE(changedSection(before, after).has_value());
}

TEST_CASE("only sections in an edited session get an id", "[session]")
{
    CHECK(Section{}.id == SectionId{});
    CHECK(Session{}.sections.front().id == SectionId{});

    auto session = newSession();
    addSection(session);

    CHECK(session.sections[0].id != SectionId{});
    CHECK(session.sections[1].id != SectionId{});
    CHECK(session.sections[0].id != session.sections[1].id);
}

TEST_CASE("chords in included sections come in order without rests", "[session]")
{
    const auto session = sessionOf(
        {{.name = "Verse",
          .slots = {slot("Em", kCommonTimeBarBeats), noChord(kCommonTimeBarBeats), slot("C", kCommonTimeBarBeats)}},
         {.name = "Chorus", .slots = {slot("G", kCommonTimeBarBeats)}},
         {.name = "Bridge"}});
    const auto chorus = std::array{session.sections[1].id};

    CHECK(chordsIn(session, {}) == std::vector{*slot("Em", kCommonTimeBarBeats).chord,
                                               *slot("C", kCommonTimeBarBeats).chord,
                                               *slot("G", kCommonTimeBarBeats).chord});
    CHECK(chordsIn(session, chorus) == std::vector{*slot("G", kCommonTimeBarBeats).chord});
}

TEST_CASE("an added section with a taken name gets the next number", "[session]")
{
    Session session;

    const auto first = addSection(session, Section{.name = "riff"});
    const auto second = addSection(session, Section{.name = "riff"});

    REQUIRE(first.has_value());
    REQUIRE(second.has_value());
    CHECK(session.sections[*second].name == "riff 2");
    CHECK(session.sections[*first].id != SectionId{});
    CHECK(session.sections[*first].id != session.sections[*second].id);
}
