// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/History.h"

#include "SessionTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <optional>
#include <string_view>

using namespace guitarcomposer;
using namespace guitarcomposer::session;
using namespace testdata;

namespace
{

std::function<void(Session&)> withChord(const std::string_view symbol)
{
    return [symbol](Session& session) { session.sections.front().slots.push_back(slot(symbol, kCommonTimeBarBeats)); };
}

void removeLastChord(Session& session)
{
    session.sections.front().slots.pop_back();
}

std::function<void(Session&)> withFirstChordReplacedBy(const std::string_view symbol)
{
    return [symbol](Session& session) { session.sections.front().slots.front() = slot(symbol, kCommonTimeBarBeats); };
}

std::function<void(Session&)> withLastChordReplacedBy(const std::string_view symbol)
{
    return [symbol](Session& session) { session.sections.front().slots.back() = slot(symbol, kCommonTimeBarBeats); };
}

std::function<void(Session&)> withChordAtStart(const std::string_view symbol)
{
    return [symbol](Session& session)
    {
        auto& slots = session.sections.front().slots;
        slots.insert(slots.begin(), slot(symbol, kCommonTimeBarBeats));
    };
}

Session sessionWith(const std::initializer_list<std::string_view> symbols)
{
    Session session;
    for (const auto symbol : symbols)
    {
        withChord(symbol)(session);
    }
    return session;
}

Session sessionWith(const std::string_view symbol)
{
    return sessionWith({symbol});
}

void startResizeEdit(History& history, const std::function<void(Session&)>& change)
{
    history.startPendingEdit("Resize chord", PendingEditKind::KeptAtEnd);
    history.changePendingEdit(PendingEditKind::KeptAtEnd, change);
}

void startTriedShapeEdit(History& history, const std::function<void(Session&)>& change)
{
    history.startPendingEdit("Change chord shape", PendingEditKind::CancelledAtEnd);
    history.changePendingEdit(PendingEditKind::CancelledAtEnd, change);
}

} // namespace

TEST_CASE("an edit can be undone and redone", "[history]")
{
    History history;

    history.edit("Insert chord", withChord("Em"));

    REQUIRE(history.undo());
    CHECK(history.session() == Session{});
    REQUIRE(history.redo());
    CHECK(history.session() == sessionWith("Em"));
}

TEST_CASE("undo and redo name the step to undo or redo", "[history]")
{
    History history;

    history.edit("Insert chord", withChord("Em"));

    CHECK(history.stepNames().undo == "Insert chord");
    CHECK_FALSE(history.stepNames().redo.has_value());
    history.undo();
    CHECK_FALSE(history.stepNames().undo.has_value());
    CHECK(history.stepNames().redo == "Insert chord");
}

TEST_CASE("an edit that changes nothing adds no step", "[history]")
{
    History history;

    history.edit("Nothing", [](Session&) {});

    CHECK_FALSE(history.stepNames().undo.has_value());
}

TEST_CASE("the song scale can be undone", "[history]")
{
    History history;

    history.edit("Set scale",
                 [](Session& session) { session.scale = key(theory::Letter::E, theory::kNatural, "aeolian"); });
    history.undo();

    CHECK_FALSE(history.session().scale.has_value());
}

TEST_CASE("a new edit drops the steps that could be redone", "[history]")
{
    History history;

    history.edit("Insert chord", withChord("Em"));
    history.undo();
    history.edit("Insert chord", withChord("C"));

    CHECK_FALSE(history.stepNames().redo.has_value());
    CHECK_FALSE(history.redo());
    CHECK(history.session() == sessionWith("C"));
}

TEST_CASE("history keeps only the last hundred steps", "[history]")
{
    History history;

    for (std::size_t step = 0; step <= kMaxUndoSteps; ++step)
    {
        history.edit("Insert chord", withChord("Em"));
    }
    for (std::size_t step = 0; step < kMaxUndoSteps; ++step)
    {
        REQUIRE(history.undo());
    }

    CHECK_FALSE(history.undo());
    CHECK(history.session() == sessionWith("Em"));
}

TEST_CASE("a resize becomes one step however many changes it holds", "[history]")
{
    History history;

    startResizeEdit(history, withChord("Em"));
    history.changePendingEdit(PendingEditKind::KeptAtEnd, withChord("C"));
    history.changePendingEdit(PendingEditKind::KeptAtEnd, withChord("G"));
    CHECK(history.endPendingEdit(PendingEditKind::KeptAtEnd));

    CHECK(history.stepNames().undo == "Resize chord");
    REQUIRE(history.undo());
    CHECK(history.session() == Session{});
    CHECK_FALSE(history.stepNames().undo.has_value());
}

TEST_CASE("a resize that ends unchanged adds no step", "[history]")
{
    History history;

    startResizeEdit(history, withChord("Em"));
    history.changePendingEdit(PendingEditKind::KeptAtEnd, removeLastChord);

    CHECK_FALSE(history.endPendingEdit(PendingEditKind::KeptAtEnd));
    CHECK_FALSE(history.stepNames().undo.has_value());
    CHECK_FALSE(history.hasPendingEdit(PendingEditKind::KeptAtEnd));
}

TEST_CASE("undo and redo do nothing during a resize", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    history.undo();
    startResizeEdit(history, withChord("C"));

    CHECK_FALSE(history.undo());
    CHECK_FALSE(history.redo());
    CHECK(history.hasPendingEdit(PendingEditKind::KeptAtEnd));
    CHECK(history.session() == sessionWith("C"));
    history.endPendingEdit(PendingEditKind::KeptAtEnd);
    CHECK(history.stepNames().undo == "Resize chord");
}

TEST_CASE("another edit first keeps the resize as its own step", "[history]")
{
    History history;
    startResizeEdit(history, withChord("Em"));

    history.edit("Insert chord", withChord("C"));

    CHECK_FALSE(history.hasPendingEdit(PendingEditKind::KeptAtEnd));
    CHECK_FALSE(history.changePendingEdit(PendingEditKind::KeptAtEnd, withChord("G")));
    CHECK(history.session() == sessionWith({"Em", "C"}));
    REQUIRE(history.undo());
    CHECK(history.session() == sessionWith("Em"));
    CHECK(history.stepNames().undo == "Resize chord");
}

TEST_CASE("starting another kept edit keeps the resize as its own step", "[history]")
{
    History history;
    startResizeEdit(history, withChord("Em"));

    history.startPendingEdit("Change mood", PendingEditKind::KeptAtEnd);

    CHECK(history.hasPendingEdit(PendingEditKind::KeptAtEnd));
    CHECK(history.stepNames().undo == "Resize chord");
}

TEST_CASE("resetting the session clears both undo and redo", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    history.edit("Insert chord", withChord("C"));
    history.undo();

    history.reset(sessionWith("G"));

    CHECK(history.session() == sessionWith("G"));
    CHECK_FALSE(history.stepNames().undo.has_value());
    CHECK_FALSE(history.stepNames().redo.has_value());
}

TEST_CASE("a load during a drag drops the rest of the drag", "[history]")
{
    History history;
    startResizeEdit(history, withChord("Em"));

    history.reset(sessionWith("G"));
    CHECK_FALSE(history.changePendingEdit(PendingEditKind::KeptAtEnd, withChord("C")));
    CHECK_FALSE(history.endPendingEdit(PendingEditKind::KeptAtEnd));

    CHECK(history.session() == sessionWith("G"));
    CHECK_FALSE(history.stepNames().undo.has_value());
}

TEST_CASE("edits report whether listeners should refresh", "[history]")
{
    History history;

    CHECK(history.edit("Insert chord", withChord("Em")));
    CHECK_FALSE(history.edit("Insert chord", [](Session&) {}));
    history.startPendingEdit("Resize chord", PendingEditKind::KeptAtEnd);
    CHECK_FALSE(history.changePendingEdit(PendingEditKind::KeptAtEnd, [](Session&) {}));
    CHECK(history.changePendingEdit(PendingEditKind::KeptAtEnd, withChord("C")));
    CHECK(history.endPendingEdit(PendingEditKind::KeptAtEnd));
    CHECK_FALSE(history.endPendingEdit(PendingEditKind::KeptAtEnd));
}

TEST_CASE("a shared session keeps its contents after later edits", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    const auto shared = history.shared();

    startResizeEdit(history, withChord("C"));
    history.endPendingEdit(PendingEditKind::KeptAtEnd);
    history.undo();
    history.reset(sessionWith("G"));

    CHECK(*shared == sessionWith("Em"));
}

TEST_CASE("only a change gives a new shared session", "[history]")
{
    History history;
    const auto before = history.shared();

    history.edit("Nothing", [](Session&) {});
    CHECK(history.shared() == before);
    history.edit("Insert chord", withChord("Em"));
    CHECK(history.shared() != before);
}

TEST_CASE("undo and redo with nothing to undo or redo change nothing", "[history]")
{
    History history{sessionWith("Em")};

    CHECK_FALSE(history.undo());
    CHECK_FALSE(history.redo());
    CHECK(history.session() == sessionWith("Em"));
}

TEST_CASE("an undo reports the section it changed", "[history]")
{
    History history;
    const auto id = history.session().sections.front().id;
    history.edit("Insert chord", withChord("Em"));

    const auto undone = history.undo();

    REQUIRE(undone);
    CHECK(undone->section == ChangedSection{.id = id, .index = 0});
}

TEST_CASE("undoing an add reports where the section was", "[history]")
{
    History history;
    history.edit("Add section", [](Session& session) { addSection(session); });
    const auto added = history.session().sections.back().id;

    const auto undone = history.undo();

    REQUIRE(undone);
    CHECK(undone->section == ChangedSection{.id = added, .index = 1});
}

TEST_CASE("an undo of a key change reports no section", "[history]")
{
    History history;
    history.edit("Change key",
                 [](Session& session) { session.scale = key(theory::Letter::E, theory::kNatural, "aeolian"); });

    const auto undone = history.undo();

    REQUIRE(undone);
    CHECK_FALSE(undone->section.has_value());
}

TEST_CASE("a kept shape becomes one step however many shapes were tried", "[history]")
{
    History history(sessionWith("Em"));

    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));
    history.changePendingEdit(PendingEditKind::CancelledAtEnd, withFirstChordReplacedBy("G"));

    CHECK(history.hasPendingEdit(PendingEditKind::CancelledAtEnd));
    CHECK(history.keepEditInsteadOfCancelling());
    CHECK_FALSE(history.hasPendingEdit(PendingEditKind::CancelledAtEnd));
    CHECK(history.stepNames().undo == "Change chord shape");
    REQUIRE(history.undo());
    CHECK(history.session() == sessionWith("Em"));
}

TEST_CASE("trying the original shape again ends the pending edit", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    history.edit("Insert chord", withChord("G"));
    history.undo();
    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));

    CHECK(history.changePendingEdit(PendingEditKind::CancelledAtEnd, withFirstChordReplacedBy("Em")));

    CHECK_FALSE(history.hasPendingEdit(PendingEditKind::CancelledAtEnd));
    CHECK(history.session() == sessionWith("Em"));
    CHECK(history.stepNames().undo == "Insert chord");
    CHECK(history.stepNames().redo == "Insert chord");
}

TEST_CASE("cancelling a tried shape brings back the session from before it", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));

    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));

    CHECK(history.endPendingEdit(PendingEditKind::CancelledAtEnd));
    CHECK_FALSE(history.hasPendingEdit(PendingEditKind::CancelledAtEnd));
    CHECK(history.session() == sessionWith("Em"));
    CHECK(history.stepNames().undo == "Insert chord");
}

TEST_CASE("another edit is its own step without the tried shape", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));

    CHECK(history.edit("Insert chord", withChord("G")));

    CHECK(history.hasPendingEdit(PendingEditKind::CancelledAtEnd));
    CHECK(history.session() == sessionWith({"C", "G"}));
    CHECK(history.sessionToSave() == sessionWith({"Em", "G"}));
    history.endPendingEdit(PendingEditKind::CancelledAtEnd);
    CHECK(history.session() == sessionWith({"Em", "G"}));
    REQUIRE(history.undo());
    CHECK(history.session() == sessionWith("Em"));
}

TEST_CASE("a tried shape kept after another edit is the last step", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));
    history.edit("Insert chord", withChord("G"));

    CHECK(history.keepEditInsteadOfCancelling());

    CHECK(history.stepNames().undo == "Change chord shape");
    REQUIRE(history.undo());
    CHECK(history.session() == sessionWith({"Em", "G"}));
    CHECK(history.stepNames().undo == "Insert chord");
}

TEST_CASE("an edit that replaces a tried shape ends the pending edit", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));

    CHECK(history.edit("Replace chord", withFirstChordReplacedBy("G")));

    CHECK_FALSE(history.hasPendingEdit(PendingEditKind::CancelledAtEnd));
    CHECK(history.session() == sessionWith("G"));
    CHECK(history.stepNames().undo == "Replace chord");
}

TEST_CASE("an edit that puts back the original shape ends the pending edit", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));

    CHECK(history.edit("Replace chord", withFirstChordReplacedBy("Em")));

    CHECK_FALSE(history.hasPendingEdit(PendingEditKind::CancelledAtEnd));
    CHECK(history.session() == sessionWith("Em"));
    CHECK(history.stepNames().undo == "Insert chord");
}

TEST_CASE("an edit that makes the same change as a tried shape adds a step", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));

    CHECK(history.edit("Replace chord", withFirstChordReplacedBy("C")));

    CHECK_FALSE(history.hasPendingEdit(PendingEditKind::CancelledAtEnd));
    CHECK(history.session() == sessionWith("C"));
    CHECK(history.stepNames().undo == "Replace chord");
    REQUIRE(history.undo());
    CHECK(history.session() == sessionWith("Em"));
}

TEST_CASE("undo and redo keep a tried shape when its chord stays the same", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    history.edit("Insert chord", withChord("G"));
    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));

    REQUIRE(history.undo());
    CHECK(history.session() == sessionWith("C"));
    CHECK(history.sessionToSave() == sessionWith("Em"));
    REQUIRE(history.redo());
    CHECK(history.session() == sessionWith({"C", "G"}));
    CHECK(history.sessionToSave() == sessionWith({"Em", "G"}));
}

TEST_CASE("undo and redo are named after real steps while a shape is tried", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    history.edit("Add chord", withChord("G"));
    history.undo();

    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));

    CHECK(history.stepNames() == StepNames{.undo = "Insert chord", .redo = "Add chord"});
}

TEST_CASE("undo with no steps keeps a tried shape", "[history]")
{
    History history(sessionWith("Em"));
    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));

    CHECK_FALSE(history.undo());

    CHECK(history.session() == sessionWith("C"));
}

TEST_CASE("a tried shape follows its chord when undo and redo move it", "[history]")
{
    History history(sessionWith("Em"));
    history.edit("Insert chord", withChordAtStart("G"));
    startTriedShapeEdit(history, withLastChordReplacedBy("C"));

    REQUIRE(history.undo());
    CHECK(history.session() == sessionWith("C"));
    REQUIRE(history.redo());
    CHECK(history.session() == sessionWith({"G", "C"}));
}

TEST_CASE("undo keeps a tried shape in the second section", "[history]")
{
    History history(withSectionIds({.sections = {oneBarChords(1), fourChords()}}));
    history.edit("Delete chord", [](Session& session) { session.sections.back().slots.pop_back(); });
    startTriedShapeEdit(history, [](Session& session)
                        { session.sections.back().slots.front() = slot("Am", kCommonTimeBarBeats); });

    REQUIRE(history.undo());

    CHECK(history.session().sections.front() == oneBarChords(1));
    CHECK(history.session().sections.back().slots.front() == slot("Am", kCommonTimeBarBeats));
    CHECK(history.sessionToSave().sections.back() == fourChords());
}

TEST_CASE("undoing the insert of a tried shape's chord cancels the shape", "[history]")
{
    History history(sessionWith("G"));
    history.edit("Insert chord", withChord("Em"));
    startTriedShapeEdit(history, withLastChordReplacedBy("C"));

    REQUIRE(history.undo());

    CHECK_FALSE(history.hasPendingEdit(PendingEditKind::CancelledAtEnd));
    CHECK(history.session() == sessionWith("G"));
    REQUIRE(history.redo());
    CHECK(history.session() == sessionWith({"G", "Em"}));
}

TEST_CASE("undoing a change to the chord of a tried shape cancels the shape", "[history]")
{
    History history(sessionWith("Em"));
    history.edit("Replace chord", withFirstChordReplacedBy("G"));
    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));

    REQUIRE(history.undo());

    CHECK_FALSE(history.hasPendingEdit(PendingEditKind::CancelledAtEnd));
    CHECK(history.session() == sessionWith("Em"));
}

TEST_CASE("undoing a resize of the chord keeps its tried shape", "[history]")
{
    History history(sessionWith("Em"));
    history.edit("Resize chord", [](Session& session) { session.sections.front().slots.front().lengthBeats = 1.0; });
    startTriedShapeEdit(history,
                        [](Session& session) { session.sections.front().slots.front().chord = chordNamed("C"); });

    REQUIRE(history.undo());

    CHECK(history.session() == sessionWith("C"));
}

TEST_CASE("a tried shape kept after an undo is the last step", "[history]")
{
    History history(sessionWith("Em"));
    history.edit("Insert chord", withChord("G"));
    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));
    history.undo();

    CHECK(history.keepEditInsteadOfCancelling());

    CHECK(history.stepNames() == StepNames{.undo = "Change chord shape", .redo = std::nullopt});
    REQUIRE(history.undo());
    CHECK(history.session() == sessionWith("Em"));
}

TEST_CASE("trying the current shape leaves no pending edit", "[history]")
{
    History history;

    startTriedShapeEdit(history, [](Session&) {});

    CHECK_FALSE(history.hasPendingEdit(PendingEditKind::CancelledAtEnd));
}

TEST_CASE("an edit that changes nothing leaves a tried shape as it was", "[history]")
{
    History history(sessionWith("Em"));
    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));

    CHECK_FALSE(history.edit("Insert chord", [](Session&) {}));

    CHECK(history.hasPendingEdit(PendingEditKind::CancelledAtEnd));
    CHECK(history.session() == sessionWith("C"));
    history.endPendingEdit(PendingEditKind::CancelledAtEnd);
    CHECK_FALSE(history.stepNames().undo.has_value());
}

TEST_CASE("a tried shape kept during a resize comes after the resize", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    startResizeEdit(history, withChord("G"));
    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));

    CHECK(history.keepEditInsteadOfCancelling());

    CHECK_FALSE(history.hasPendingEdit(PendingEditKind::KeptAtEnd));
    CHECK(history.session() == sessionWith({"C", "G"}));
    REQUIRE(history.undo());
    CHECK(history.session() == sessionWith({"Em", "G"}));
    CHECK(history.stepNames().undo == "Resize chord");
}

TEST_CASE("a resize is one step without the tried shape", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));

    startResizeEdit(history, withChord("G"));
    history.changePendingEdit(PendingEditKind::KeptAtEnd, withChord("D"));
    CHECK(*history.committedSession() == sessionWith("Em"));
    CHECK_FALSE(history.undo());
    history.endPendingEdit(PendingEditKind::KeptAtEnd);

    CHECK(history.hasPendingEdit(PendingEditKind::CancelledAtEnd));
    CHECK(history.session() == sessionWith({"C", "G", "D"}));
    CHECK(*history.committedSession() == sessionWith({"Em", "G", "D"}));
    history.endPendingEdit(PendingEditKind::CancelledAtEnd);
    CHECK(history.stepNames().undo == "Resize chord");
    REQUIRE(history.undo());
    CHECK(history.session() == sessionWith("Em"));
}

TEST_CASE("an unchanged resize with a tried shape adds no step", "[history]")
{
    History history(sessionWith("Em"));
    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));

    history.startPendingEdit("Resize chord", PendingEditKind::KeptAtEnd);

    CHECK_FALSE(history.endPendingEdit(PendingEditKind::KeptAtEnd));
    history.endPendingEdit(PendingEditKind::CancelledAtEnd);
    CHECK_FALSE(history.stepNames().undo.has_value());
}

TEST_CASE("the session to save has the resize but not the tried shape", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));

    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));
    startResizeEdit(history, withChord("G"));

    CHECK(history.sessionToSave() == sessionWith({"Em", "G"}));
    history.keepEditInsteadOfCancelling();
    CHECK(history.sessionToSave() == sessionWith({"C", "G"}));
}

TEST_CASE("the committed session changes only when a tried shape is kept", "[history]")
{
    History history(sessionWith("Em"));

    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));
    CHECK(*history.committedSession() == sessionWith("Em"));
    history.endPendingEdit(PendingEditKind::CancelledAtEnd);
    CHECK(*history.committedSession() == sessionWith("Em"));

    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));
    history.keepEditInsteadOfCancelling();
    CHECK(*history.committedSession() == sessionWith("C"));
}

TEST_CASE("the committed session changes when a resize ends", "[history]")
{
    History history;
    startResizeEdit(history, withChord("C"));
    CHECK(*history.committedSession() == Session{});

    history.endPendingEdit(PendingEditKind::KeptAtEnd);

    CHECK(*history.committedSession() == sessionWith("C"));
}

TEST_CASE("resetting the session drops a tried shape", "[history]")
{
    History history(sessionWith("Em"));
    startTriedShapeEdit(history, withFirstChordReplacedBy("C"));

    history.reset(sessionWith("G"));

    CHECK_FALSE(history.hasPendingEdit(PendingEditKind::CancelledAtEnd));
    CHECK_FALSE(history.keepEditInsteadOfCancelling());
    CHECK(history.session() == sessionWith("G"));
}
