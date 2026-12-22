// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/SectionSelection.h"

#include "SessionTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <string>
#include <vector>

using namespace guitarcomposer::plugin;
using namespace testdata;

namespace
{

using guitarcomposer::session::Section;
using guitarcomposer::session::SectionId;
using guitarcomposer::session::Session;

Section withChords(const std::string& name)
{
    auto section = fourChords();
    section.name = name;
    return section;
}

Section withRests(const std::string& name)
{
    return {.name = name, .slots = {noChord(kCommonTimeBarBeats)}};
}

Session sessionOf(std::vector<Section> sections)
{
    return withSectionIds({.sections = std::move(sections)});
}

SectionId idAt(const Session& session, const std::size_t index)
{
    return session.sections[index].id;
}

Session withoutSection(Session session, const std::size_t index)
{
    session.sections.erase(session.sections.begin() + static_cast<std::ptrdiff_t>(index));
    return session;
}

} // namespace

TEST_CASE("ctrl+click adds and removes a tab", "[section-selection]")
{
    const auto session = sessionOf({withChords("Verse"), withChords("Chorus")});
    const auto a = idAt(session, 0);
    const auto b = idAt(session, 1);

    const auto added = toggledSelection({a}, b, a);
    CHECK(added == std::vector{a, b});
    CHECK(toggledSelection(added, b, a) == std::vector{a});
}

TEST_CASE("the current section stays selected", "[section-selection]")
{
    const auto session = sessionOf({withChords("Verse"), withChords("Chorus")});
    const auto a = idAt(session, 0);

    CHECK(toggledSelection({a}, a, a) == std::vector{a});
}

TEST_CASE("deleted sections leave the selection", "[section-selection]")
{
    const auto session = sessionOf({withChords("Verse"), withChords("Chorus")});
    const auto a = idAt(session, 0);
    const auto b = idAt(session, 1);

    CHECK(stillSelected({a, b}, withoutSection(session, 1), a) == std::vector{a});
}

TEST_CASE("opening an unselected tab elsewhere resets the selection", "[section-selection]")
{
    const auto session = sessionOf({withChords("Verse"), withChords("Chorus"), withChords("Bridge")});
    const auto a = idAt(session, 0);
    const auto b = idAt(session, 1);
    const auto c = idAt(session, 2);

    CHECK(stillSelected({a, b}, session, c) == std::vector{c});
    CHECK(stillSelected({a, b}, session, b) == std::vector{a, b});
}

TEST_CASE("deleted sections drop out of a section list", "[section-selection]")
{
    const auto session = sessionOf({withChords("Verse"), withChords("Chorus")});
    const auto b = idAt(session, 1);

    CHECK(existingSections({b}, session) == std::vector{b});
    CHECK(existingSections({b}, withoutSection(session, 1)).empty());
}

TEST_CASE("selected needs two tabs and chords", "[section-selection]")
{
    const auto session = sessionOf({withChords("Verse"), withChords("Chorus")});
    const auto a = idAt(session, 0);
    const auto b = idAt(session, 1);

    CHECK_FALSE(availableDetectSources(session, a, {a}).selected);
    CHECK(availableDetectSources(session, a, {a, b}).selected);
}

TEST_CASE("sections with only rests can't be detected from", "[section-selection]")
{
    const auto session = sessionOf({withRests("Intro"), withChords("Verse")});
    const auto a = idAt(session, 0);

    CHECK(availableDetectSources(session, a, {a}) ==
          AvailableDetectSources{.current = false, .selected = false, .all = true});

    const auto silent = sessionOf({withRests("Intro"), withRests("Outro")});
    const auto c = idAt(silent, 0);
    const auto d = idAt(silent, 1);
    CHECK(availableDetectSources(silent, c, {c, d}) == AvailableDetectSources{});
}

TEST_CASE("current reads only the current section", "[section-selection]")
{
    const auto session = sessionOf({withRests("Intro"), withChords("Verse")});
    const auto a = idAt(session, 0);
    const auto b = idAt(session, 1);

    CHECK(availableDetectSources(session, a, {a, b}) ==
          AvailableDetectSources{.current = false, .selected = true, .all = true});
}

TEST_CASE("each source names its sections", "[section-selection]")
{
    const auto session = sessionOf({withChords("Verse"), withChords("Chorus")});
    const auto a = idAt(session, 0);
    const auto b = idAt(session, 1);

    CHECK(detectSections(DetectSource::Current, a, {a, b}) == std::vector{a});
    CHECK(detectSections(DetectSource::Selected, a, {a, b}) == std::vector{a, b});
    CHECK(detectSections(DetectSource::All, a, {a, b}).empty());
}

TEST_CASE("the ranking text names the sections the scales fit best", "[section-selection]")
{
    CHECK(rankingText({}) == "Best fit for all sections");
    const std::vector<std::string> names{"Verse", "Chorus"};
    CHECK(rankingText(names) == "Best fit for Verse, Chorus");
}
