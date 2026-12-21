// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/History.h"

#include "SketchTestData.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <functional>
#include <string_view>

using namespace guitarcomposer;
using namespace guitarcomposer::sketch;
using namespace testdata;

namespace
{

std::function<void(Sketch&)> withChord(const std::string_view symbol)
{
    return [symbol](Sketch& sketch) { sketch.sections.front().slots.push_back(slot(symbol, kCommonTimeBarBeats)); };
}

Sketch sketchWith(const std::string_view symbol)
{
    Sketch sketch;
    withChord(symbol)(sketch);
    return sketch;
}

} // namespace

TEST_CASE("an edit can be undone and redone", "[history]")
{
    History history;

    history.edit("Insert chord", withChord("Em"));

    REQUIRE(history.undo());
    CHECK(history.sketch() == Sketch{});
    REQUIRE(history.redo());
    CHECK(history.sketch() == sketchWith("Em"));
}

TEST_CASE("undo and redo name the step they take back", "[history]")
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

    history.edit("Nothing", [](Sketch&) {});

    CHECK_FALSE(history.stepNames().undo.has_value());
}

TEST_CASE("the song scale can be undone", "[history]")
{
    History history;

    history.edit("Set scale",
                 [](Sketch& sketch) { sketch.scale = key(theory::Letter::E, theory::kNatural, "aeolian"); });
    history.undo();

    CHECK_FALSE(history.sketch().scale.has_value());
}

TEST_CASE("a new edit drops the steps that could be redone", "[history]")
{
    History history;

    history.edit("Insert chord", withChord("Em"));
    history.undo();
    history.edit("Insert chord", withChord("C"));

    CHECK_FALSE(history.stepNames().redo.has_value());
    CHECK_FALSE(history.redo());
    CHECK(history.sketch() == sketchWith("C"));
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
    CHECK(history.sketch() == sketchWith("Em"));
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
    CHECK(history.sketch() == Sketch{});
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
    CHECK(history.sketch() == sketchWith("C"));
    history.endTransaction();
    CHECK(history.stepNames().undo == "Move chord");
}

TEST_CASE("resetting the sketch clears both undo and redo", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    history.edit("Insert chord", withChord("C"));
    history.undo();

    history.reset(sketchWith("G"));

    CHECK(history.sketch() == sketchWith("G"));
    CHECK_FALSE(history.stepNames().undo.has_value());
    CHECK_FALSE(history.stepNames().redo.has_value());
}

TEST_CASE("a load during a drag drops the rest of the drag", "[history]")
{
    History history;
    history.beginTransaction("Resize chord");
    history.edit("Resize chord", withChord("Em"));

    history.reset(sketchWith("G"));
    CHECK_FALSE(history.edit("Resize chord", withChord("C")));
    CHECK(history.inTransaction());
    CHECK_FALSE(history.endTransaction());

    CHECK(history.sketch() == sketchWith("G"));
    CHECK_FALSE(history.stepNames().undo.has_value());
    CHECK_FALSE(history.inTransaction());
}

TEST_CASE("edits report whether listeners should refresh", "[history]")
{
    History history;

    CHECK(history.edit("Insert chord", withChord("Em")));
    CHECK_FALSE(history.edit("Insert chord", [](Sketch&) {}));
    history.beginTransaction("Resize chord");
    CHECK_FALSE(history.edit("Resize chord", [](Sketch&) {}));
    CHECK(history.edit("Resize chord", withChord("C")));
    CHECK(history.endTransaction());
    CHECK_FALSE(history.endTransaction());
}

TEST_CASE("a shared sketch keeps its contents after later edits", "[history]")
{
    History history;
    history.edit("Insert chord", withChord("Em"));
    const auto shared = history.shared();

    history.beginTransaction("Resize chord");
    history.edit("Resize chord", withChord("C"));
    history.endTransaction();
    history.undo();
    history.reset(sketchWith("G"));

    CHECK(*shared == sketchWith("Em"));
}

TEST_CASE("only a change gives a new shared sketch", "[history]")
{
    History history;
    const auto before = history.shared();

    history.edit("Nothing", [](Sketch&) {});
    CHECK(history.shared() == before);
    history.edit("Insert chord", withChord("Em"));
    CHECK(history.shared() != before);
}

TEST_CASE("undo and redo with nothing to take back change nothing", "[history]")
{
    History history{sketchWith("Em")};

    CHECK_FALSE(history.undo());
    CHECK_FALSE(history.redo());
    CHECK(history.sketch() == sketchWith("Em"));
}

TEST_CASE("an undo reports the section it changed", "[history]")
{
    History history;
    const auto id = history.sketch().sections.front().id;
    history.edit("Insert chord", withChord("Em"));

    const auto undone = history.undo();

    REQUIRE(undone);
    CHECK(undone->section == ChangedSection{.id = id, .index = 0});
}

TEST_CASE("undoing an add reports where the section was", "[history]")
{
    History history;
    history.edit("Add section", [](Sketch& sketch) { addSection(sketch); });
    const auto added = history.sketch().sections.back().id;

    const auto undone = history.undo();

    REQUIRE(undone);
    CHECK(undone->section == ChangedSection{.id = added, .index = 1});
}

TEST_CASE("an undo of a key change reports no section", "[history]")
{
    History history;
    history.edit("Change key",
                 [](Sketch& sketch) { sketch.scale = key(theory::Letter::E, theory::kNatural, "aeolian"); });

    const auto undone = history.undo();

    REQUIRE(undone);
    CHECK_FALSE(undone->section.has_value());
}
