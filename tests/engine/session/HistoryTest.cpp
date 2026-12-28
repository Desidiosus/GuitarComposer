// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/History.h"

#include "SessionTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <functional>
#include <initializer_list>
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

std::function<void(Session&)> withFirstChord(const std::string_view symbol)
{
    return [symbol](Session& session) { session.sections.front().slots.front() = slot(symbol, kCommonTimeBarBeats); };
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

TEST_CASE("a transaction becomes one step however many edits it holds", "[history]")
{
    History history;

    history.beginTransaction("Resize chord");
    history.edit("Insert chord", withChord("Em"));
    history.edit("Insert chord", withChord("C"));
    history.edit("Insert chord", withChord("G"));
    history.endTransaction();

    CHECK(history.stepNames().undo == "Resize chord");
    REQUIRE(history.undo());
    CHECK(history.session() == Session{});
    CHECK_FALSE(history.stepNames().undo.has_value());
}

TEST_CASE("a transaction that ends unchanged adds no step", "[history]")
{
    History history;

    history.beginTransaction("Resize chord");
    history.endTransaction();

    CHECK_FALSE(history.stepNames().undo.has_value());
    CHECK_FALSE(history.inTransaction());
}

TEST_CASE("undo and redo during a transaction are ignored", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    history.undo();
    history.beginTransaction("Move chord");
    history.edit("Insert chord", withChord("C"));

    CHECK_FALSE(history.undo());
    CHECK_FALSE(history.redo());
    CHECK(history.inTransaction());
    CHECK(history.session() == sessionWith("C"));
    history.endTransaction();
    CHECK(history.stepNames().undo == "Move chord");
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
    history.beginTransaction("Resize chord");
    history.edit("Resize chord", withChord("Em"));

    history.reset(sessionWith("G"));
    CHECK_FALSE(history.edit("Resize chord", withChord("C")));
    CHECK(history.inTransaction());
    CHECK_FALSE(history.endTransaction());

    CHECK(history.session() == sessionWith("G"));
    CHECK_FALSE(history.stepNames().undo.has_value());
    CHECK_FALSE(history.inTransaction());
}

TEST_CASE("edits report whether listeners should refresh", "[history]")
{
    History history;

    CHECK(history.edit("Insert chord", withChord("Em")));
    CHECK_FALSE(history.edit("Insert chord", [](Session&) {}));
    history.beginTransaction("Resize chord");
    CHECK_FALSE(history.edit("Resize chord", [](Session&) {}));
    CHECK(history.edit("Resize chord", withChord("C")));
    CHECK(history.endTransaction());
    CHECK_FALSE(history.endTransaction());
}

TEST_CASE("a shared session keeps its contents after later edits", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    const auto shared = history.shared();

    history.beginTransaction("Resize chord");
    history.edit("Resize chord", withChord("C"));
    history.endTransaction();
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

TEST_CASE("a kept pending edit becomes one step however many edits it holds", "[history]")
{
    History history;

    history.applyPendingEdit("Change chord shape", withChord("Em"));
    history.applyPendingEdit("Change chord shape", withChord("C"));

    CHECK(history.hasPendingEdit());
    CHECK(history.keepPendingEdit());
    CHECK_FALSE(history.hasPendingEdit());
    CHECK(history.stepNames().undo == "Change chord shape");
    REQUIRE(history.undo());
    CHECK(history.session() == Session{});
}

TEST_CASE("a pending edit back at the original ends", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    history.edit("Insert chord", withChord("G"));
    history.undo();
    history.applyPendingEdit("Change chord shape", withChord("C"));

    CHECK(history.applyPendingEdit("Change chord shape", removeLastChord));

    CHECK_FALSE(history.hasPendingEdit());
    CHECK(history.session() == sessionWith("Em"));
    CHECK(history.stepNames().undo == "Insert chord");
    CHECK(history.stepNames().redo == "Insert chord");
}

TEST_CASE("a cancelled pending edit brings back the session from before it", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));

    history.applyPendingEdit("Change chord shape", withChord("C"));

    CHECK(history.cancelPendingEdit());
    CHECK_FALSE(history.hasPendingEdit());
    CHECK(history.session() == sessionWith("Em"));
    CHECK(history.stepNames().undo == "Insert chord");
}

TEST_CASE("another edit is its own step without the pending edit", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    history.applyPendingEdit("Change chord shape", withFirstChord("C"));

    CHECK(history.edit("Insert chord", withChord("G")));

    CHECK(history.hasPendingEdit());
    CHECK(history.session() == sessionWith({"C", "G"}));
    CHECK(history.sessionWithoutPendingEdit() == sessionWith({"Em", "G"}));
    history.cancelPendingEdit();
    CHECK(history.session() == sessionWith({"Em", "G"}));
    REQUIRE(history.undo());
    CHECK(history.session() == sessionWith("Em"));
}

TEST_CASE("a pending edit kept after another edit is the last step", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    history.applyPendingEdit("Change chord shape", withFirstChord("C"));
    history.edit("Insert chord", withChord("G"));

    CHECK(history.keepPendingEdit());

    CHECK(history.stepNames().undo == "Change chord shape");
    REQUIRE(history.undo());
    CHECK(history.session() == sessionWith({"Em", "G"}));
    CHECK(history.stepNames().undo == "Insert chord");
}

TEST_CASE("an edit that replaces what the pending edit changed ends it", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    history.applyPendingEdit("Change chord shape", withFirstChord("C"));

    CHECK(history.edit("Replace chord", withFirstChord("G")));

    CHECK_FALSE(history.hasPendingEdit());
    CHECK(history.session() == sessionWith("G"));
    CHECK(history.stepNames().undo == "Replace chord");
}

TEST_CASE("an edit that puts back what the pending edit changed ends it", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    history.applyPendingEdit("Change chord shape", withFirstChord("C"));

    CHECK(history.edit("Replace chord", withFirstChord("Em")));

    CHECK_FALSE(history.hasPendingEdit());
    CHECK(history.session() == sessionWith("Em"));
    CHECK(history.stepNames().undo == "Insert chord");
}

TEST_CASE("an edit with the same change as the pending edit ends it and adds a step", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    history.applyPendingEdit("Change chord shape", withFirstChord("C"));

    CHECK(history.edit("Replace chord", withFirstChord("C")));

    CHECK_FALSE(history.hasPendingEdit());
    CHECK(history.session() == sessionWith("C"));
    CHECK(history.stepNames().undo == "Replace chord");
    REQUIRE(history.undo());
    CHECK(history.session() == sessionWith("Em"));
}

TEST_CASE("undo and redo during a pending edit only cancel it", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    history.edit("Insert chord", withChord("G"));
    history.undo();
    history.applyPendingEdit("Change chord shape", withChord("C"));

    CHECK(history.undo());
    CHECK(history.session() == sessionWith("Em"));
    history.applyPendingEdit("Change chord shape", withChord("C"));
    CHECK(history.redo());
    CHECK(history.session() == sessionWith("Em"));
    CHECK(history.stepNames().redo == "Insert chord");
}

TEST_CASE("undo is named after the pending edit while it is pending", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    history.edit("Insert chord", withChord("G"));
    history.undo();

    history.applyPendingEdit("Change chord shape", withChord("C"));

    CHECK(history.stepNames().undo == "Change chord shape");
    CHECK_FALSE(history.stepNames().redo.has_value());
}

TEST_CASE("an edit that changes nothing leaves no pending edit", "[history]")
{
    History history;

    CHECK_FALSE(history.applyPendingEdit("Change chord shape", [](Session&) {}));

    CHECK_FALSE(history.hasPendingEdit());
}

TEST_CASE("another edit that changes nothing leaves the pending edit as it was", "[history]")
{
    History history;
    history.applyPendingEdit("Change chord shape", withChord("C"));

    CHECK_FALSE(history.edit("Insert chord", [](Session&) {}));

    CHECK(history.hasPendingEdit());
    CHECK(history.session() == sessionWith("C"));
    history.cancelPendingEdit();
    CHECK_FALSE(history.stepNames().undo.has_value());
}

TEST_CASE("a pending edit is ignored during a transaction", "[history]")
{
    History history;
    history.beginTransaction("Resize chord");

    CHECK_FALSE(history.applyPendingEdit("Change chord shape", withChord("C")));

    CHECK_FALSE(history.hasPendingEdit());
    CHECK(history.session() == Session{});
}

TEST_CASE("a transaction during a pending edit is one step without it", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    history.applyPendingEdit("Change chord shape", withFirstChord("C"));

    history.beginTransaction("Insert chords");
    history.edit("Insert chord", withChord("G"));
    history.edit("Insert chord", withChord("D"));
    CHECK(*history.committedSession() == sessionWith("Em"));
    CHECK_FALSE(history.undo());
    history.endTransaction();

    CHECK(history.session() == sessionWith({"C", "G", "D"}));
    CHECK(*history.committedSession() == sessionWith({"Em", "G", "D"}));
    history.cancelPendingEdit();
    CHECK(history.stepNames().undo == "Insert chords");
    REQUIRE(history.undo());
    CHECK(history.session() == sessionWith("Em"));
}

TEST_CASE("an unchanged transaction during a pending edit adds no step", "[history]")
{
    History history;
    history.applyPendingEdit("Change chord shape", withChord("C"));

    history.beginTransaction("Resize chord");

    CHECK_FALSE(history.endTransaction());
    history.cancelPendingEdit();
    CHECK_FALSE(history.stepNames().undo.has_value());
}

TEST_CASE("the session without the pending edit holds what was there before it", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));

    history.applyPendingEdit("Change chord shape", withChord("C"));

    CHECK(history.sessionWithoutPendingEdit() == sessionWith("Em"));
    history.keepPendingEdit();
    CHECK(history.sessionWithoutPendingEdit() == history.session());
}

TEST_CASE("the committed session changes only when a pending edit is kept", "[history]")
{
    History history;

    history.applyPendingEdit("Change chord shape", withChord("C"));
    CHECK(*history.committedSession() == Session{});
    history.cancelPendingEdit();
    CHECK(*history.committedSession() == Session{});

    history.applyPendingEdit("Change chord shape", withChord("C"));
    history.keepPendingEdit();
    CHECK(*history.committedSession() == sessionWith("C"));
}

TEST_CASE("the committed session changes when a transaction ends", "[history]")
{
    History history;
    history.beginTransaction("Resize chord");
    history.edit("Resize chord", withChord("C"));
    CHECK(*history.committedSession() == Session{});

    history.endTransaction();

    CHECK(*history.committedSession() == sessionWith("C"));
}

TEST_CASE("resetting the session drops the pending edit", "[history]")
{
    History history;
    history.applyPendingEdit("Change chord shape", withChord("C"));

    history.reset(sessionWith("G"));

    CHECK_FALSE(history.hasPendingEdit());
    CHECK_FALSE(history.keepPendingEdit());
    CHECK(history.session() == sessionWith("G"));
}
