// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Moods.h"

#include "engine/sketch/History.h"

#include <catch2/catch_test_macros.hpp>
#include <string>
#include <string_view>
#include <vector>

using namespace guitarcomposer::sketch;

using Moods = std::vector<std::string>;

TEST_CASE("toggling a mood adds it at the end", "[moods]")
{
    CHECK(toggledMoods({"calm"}, "hopeful") == Moods{"calm", "hopeful"});
}

TEST_CASE("toggling a held mood removes it", "[moods]")
{
    CHECK(toggledMoods({"calm", "hopeful"}, "calm") == Moods{"hopeful"});
}

TEST_CASE("a fourth mood is not added", "[moods]")
{
    const Moods full{"calm", "hopeful", "warm"};

    CHECK(toggledMoods(full, "dark") == full);
}

TEST_CASE("a word outside the list is not added", "[moods]")
{
    CHECK(toggledMoods({}, "summery").empty());
    CHECK_FALSE(isMoodWord("summery"));
    CHECK(isMoodWord("mysterious"));
}

TEST_CASE("a mood session of three picks is one undo step", "[moods]")
{
    constexpr std::string_view kChangeMood = "Change mood";
    History history;
    const auto pick = [&history, kChangeMood](const std::string_view word)
    {
        history.edit(kChangeMood, [word](Sketch& sketch)
                     { sketch.sections.front().moods = toggledMoods(sketch.sections.front().moods, word); });
    };

    history.beginTransaction(kChangeMood);
    pick("calm");
    pick("hopeful");
    pick("warm");
    history.endTransaction();

    CHECK(history.sketch().sections.front().moods == Moods{"calm", "hopeful", "warm"});
    CHECK(history.stepNames().undo == std::string(kChangeMood));
    history.undo();
    CHECK(history.sketch().sections.front().moods.empty());
    CHECK_FALSE(history.stepNames().undo.has_value());
}

TEST_CASE("valid moods skip unknown and repeated words and stop at three", "[moods]")
{
    CHECK(validMoods({"calm", "summery", "calm", "warm", "dark", "tense"}) == Moods{"calm", "warm", "dark"});
}
