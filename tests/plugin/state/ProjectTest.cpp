// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/Project.h"

#include "SessionTestData.h"
#include "TestHelpers.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <string_view>

using namespace guitarcomposer::plugin;

namespace
{

using guitarcomposer::session::newSectionId;
using guitarcomposer::session::PendingEditKind;
using guitarcomposer::session::Section;
using guitarcomposer::session::SectionId;
using guitarcomposer::session::Session;
using testdata::key;
namespace theory = guitarcomposer::theory;

constexpr auto kStep = "Edit";

SectionId idAt(const Project& project, const std::size_t index)
{
    return project.session().sections[index].id;
}

Project projectWithSections(const std::size_t count)
{
    Project project;
    for (std::size_t added = 1; added < count; ++added)
    {
        project.edit(kStep, [](Session& session) { guitarcomposer::session::addSection(session); });
    }
    return project;
}

void deleteSectionAt(Project& project, const std::size_t index)
{
    project.edit(kStep, [index](Session& session) { guitarcomposer::session::deleteSection(session, index); });
}

void renameSectionAt(Project& project, const std::size_t index)
{
    project.edit(kStep, [index](Session& session) { session.sections[index].name = "Renamed"; });
}

void setOnlyChord(Section& section, const std::string_view symbol)
{
    section.slots = {testdata::slot(symbol, testdata::kCommonTimeBarBeats)};
}

void startTriedShapeEdit(Project& project, const std::string_view symbol)
{
    project.startPendingEdit("Change chord shape", PendingEditKind::CancelledAtEnd);
    project.changePendingEdit(PendingEditKind::CancelledAtEnd,
                              [symbol](Section& section) { setOnlyChord(section, symbol); });
}

} // namespace

TEST_CASE("deleting the current section opens the one to its left", "[project-session]")
{
    auto project = projectWithSections(3);
    project.open(idAt(project, 2));

    deleteSectionAt(project, 2);

    CHECK(project.currentSectionId() == idAt(project, 1));
}

TEST_CASE("deleting the current first section opens the new first", "[project-session]")
{
    auto project = projectWithSections(3);
    const auto second = idAt(project, 1);

    deleteSectionAt(project, 0);

    CHECK(project.currentSectionId() == second);
}

TEST_CASE("deleting another section keeps the current one", "[project-session]")
{
    auto project = projectWithSections(3);
    const auto open = idAt(project, 2);
    project.open(open);

    deleteSectionAt(project, 0);

    CHECK(project.currentSectionId() == open);
}

TEST_CASE("undo opens the section it changed", "[project-session]")
{
    auto project = projectWithSections(3);
    renameSectionAt(project, 2);
    project.open(idAt(project, 0));

    CHECK(project.undo());
    CHECK(project.currentSectionId() == idAt(project, 2));
}

TEST_CASE("undoing an added current section opens the one to its left", "[project-session]")
{
    auto project = projectWithSections(3);
    project.open(idAt(project, 2));

    CHECK(project.undo());
    CHECK(project.currentSectionId() == idAt(project, 1));
}

TEST_CASE("redoing a delete of the current section opens the one to its left", "[project-session]")
{
    auto project = projectWithSections(3);
    deleteSectionAt(project, 1);
    project.undo();
    project.open(idAt(project, 1));

    CHECK(project.redo());
    CHECK(project.currentSectionId() == idAt(project, 0));
}

TEST_CASE("redoing a delete of the current first section opens the new first", "[project-session]")
{
    auto project = projectWithSections(2);
    const auto second = idAt(project, 1);
    deleteSectionAt(project, 0);
    project.undo();
    project.open(idAt(project, 0));

    CHECK(project.redo());
    CHECK(project.currentSectionId() == second);
}

TEST_CASE("undo that changed no section keeps the current one", "[project-session]")
{
    auto project = projectWithSections(2);
    project.edit(kStep, [](Session& session) { session.scale = key(theory::Letter::E, theory::kNatural, "aeolian"); });
    const auto open = idAt(project, 1);
    project.open(open);

    CHECK(project.undo());
    CHECK(project.currentSectionId() == open);
}

TEST_CASE("loading a session without the saved current section opens the first", "[project-session]")
{
    Project project;
    const auto loaded = projectWithSections(2).session();

    project.reset(loaded, newSectionId());

    CHECK(project.currentSectionId() == loaded.sections.front().id);
}

TEST_CASE("loading a session keeps the saved current section", "[project-session]")
{
    Project project;
    const auto loaded = projectWithSections(2).session();

    project.reset(loaded, loaded.sections[1].id);

    CHECK(project.currentSectionId() == loaded.sections[1].id);
}

TEST_CASE("opening an unknown section keeps the current one", "[project-session]")
{
    auto project = projectWithSections(2);
    const auto open = project.currentSectionId();

    CHECK_FALSE(project.open(newSectionId()));
    CHECK(project.currentSectionId() == open);
}

TEST_CASE("opening another section cancels a tried shape", "[project-session]")
{
    auto project = projectWithSections(2);
    project.edit(kStep, [](Session& session) { setOnlyChord(session.sections[0], "Em"); });
    const auto before = project.session();
    startTriedShapeEdit(project, "C");

    REQUIRE(project.open(idAt(project, 1)));

    CHECK_FALSE(project.hasPendingEdit(PendingEditKind::CancelledAtEnd));
    CHECK(project.session() == before);
}

TEST_CASE("undo in another section cancels a tried shape", "[project-session]")
{
    auto project = projectWithSections(2);
    project.edit(kStep, [](Session& session) { setOnlyChord(session.sections[0], "Em"); });
    renameSectionAt(project, 1);
    const auto before = project.session();
    startTriedShapeEdit(project, "C");

    REQUIRE(project.undo());

    CHECK(project.currentSectionId() == idAt(project, 1));
    CHECK_FALSE(project.hasPendingEdit(PendingEditKind::CancelledAtEnd));
    REQUIRE(project.redo());
    CHECK(project.session() == before);
}

TEST_CASE("a pending edit changes only the current section", "[project-session]")
{
    auto project = projectWithSections(2);
    const auto firstSection = project.session().sections[0];
    project.open(idAt(project, 1));

    project.startPendingEdit(kStep, PendingEditKind::KeptAtEnd);
    project.changePendingEdit(PendingEditKind::KeptAtEnd, [](Section& section) { section.name = "Pending"; });

    CHECK(project.session().sections[0] == firstSection);
    CHECK(project.session().sections[1].name == "Pending");
}
