// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ProjectSession.h"

#include "TestHelpers.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>

using namespace guitarcomposer::plugin;

namespace
{

using guitarcomposer::sketch::newSectionId;
using guitarcomposer::sketch::SectionId;
using guitarcomposer::sketch::Sketch;
using testdata::key;
namespace theory = guitarcomposer::theory;

constexpr auto kStep = "Edit";

SectionId idAt(const ProjectSession& session, const std::size_t index)
{
    return session.sketch().sections[index].id;
}

ProjectSession sessionWithSections(const std::size_t count)
{
    ProjectSession session;
    for (std::size_t added = 1; added < count; ++added)
    {
        session.edit(kStep, [](Sketch& sketch) { guitarcomposer::sketch::addSection(sketch); });
    }
    return session;
}

void deleteSectionAt(ProjectSession& session, const std::size_t index)
{
    session.edit(kStep, [index](Sketch& sketch) { guitarcomposer::sketch::deleteSection(sketch, index); });
}

void renameSectionAt(ProjectSession& session, const std::size_t index)
{
    session.edit(kStep, [index](Sketch& sketch) { sketch.sections[index].name = "Renamed"; });
}

} // namespace

TEST_CASE("deleting the current section opens the one to its left", "[project-session]")
{
    auto session = sessionWithSections(3);
    session.open(idAt(session, 2));

    deleteSectionAt(session, 2);

    CHECK(session.currentSectionId() == idAt(session, 1));
}

TEST_CASE("deleting the current first section opens the new first", "[project-session]")
{
    auto session = sessionWithSections(3);
    const auto second = idAt(session, 1);

    deleteSectionAt(session, 0);

    CHECK(session.currentSectionId() == second);
}

TEST_CASE("deleting another section keeps the current one", "[project-session]")
{
    auto session = sessionWithSections(3);
    const auto open = idAt(session, 2);
    session.open(open);

    deleteSectionAt(session, 0);

    CHECK(session.currentSectionId() == open);
}

TEST_CASE("undo opens the section it changed", "[project-session]")
{
    auto session = sessionWithSections(3);
    renameSectionAt(session, 2);
    session.open(idAt(session, 0));

    CHECK(session.undo());
    CHECK(session.currentSectionId() == idAt(session, 2));
}

TEST_CASE("undoing an added current section opens the one to its left", "[project-session]")
{
    auto session = sessionWithSections(3);
    session.open(idAt(session, 2));

    CHECK(session.undo());
    CHECK(session.currentSectionId() == idAt(session, 1));
}

TEST_CASE("redoing a delete of the current section opens the one to its left", "[project-session]")
{
    auto session = sessionWithSections(3);
    deleteSectionAt(session, 1);
    session.undo();
    session.open(idAt(session, 1));

    CHECK(session.redo());
    CHECK(session.currentSectionId() == idAt(session, 0));
}

TEST_CASE("redoing a delete of the current first section opens the new first", "[project-session]")
{
    auto session = sessionWithSections(2);
    const auto second = idAt(session, 1);
    deleteSectionAt(session, 0);
    session.undo();
    session.open(idAt(session, 0));

    CHECK(session.redo());
    CHECK(session.currentSectionId() == second);
}

TEST_CASE("undo that changed no section keeps the current one", "[project-session]")
{
    auto session = sessionWithSections(2);
    session.edit(kStep, [](Sketch& sketch) { sketch.scale = key(theory::Letter::E, theory::kNatural, "aeolian"); });
    const auto open = idAt(session, 1);
    session.open(open);

    CHECK(session.undo());
    CHECK(session.currentSectionId() == open);
}

TEST_CASE("loading a sketch without the saved current section opens the first", "[project-session]")
{
    ProjectSession session;
    const auto loaded = sessionWithSections(2).sketch();

    session.reset(loaded, newSectionId());

    CHECK(session.currentSectionId() == loaded.sections.front().id);
}

TEST_CASE("loading a sketch keeps the saved current section", "[project-session]")
{
    ProjectSession session;
    const auto loaded = sessionWithSections(2).sketch();

    session.reset(loaded, loaded.sections[1].id);

    CHECK(session.currentSectionId() == loaded.sections[1].id);
}

TEST_CASE("opening an unknown section keeps the current one", "[project-session]")
{
    auto session = sessionWithSections(2);
    const auto open = session.currentSectionId();

    CHECK_FALSE(session.open(newSectionId()));
    CHECK(session.currentSectionId() == open);
}
