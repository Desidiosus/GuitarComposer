// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/sketch/Moods.h"

#include <catch2/catch_test_macros.hpp>
#include <string>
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
TEST_CASE("kept moods skip unknown and repeated words and stop at three", "[moods]")
{
    CHECK(keptMoods({"calm", "summery", "calm", "warm", "dark", "tense"}) == Moods{"calm", "warm", "dark"});
}

