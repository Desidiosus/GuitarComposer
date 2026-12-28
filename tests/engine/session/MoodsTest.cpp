// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/Moods.h"

#include "engine/session/History.h"

#include <catch2/catch_test_macros.hpp>
#include <string>
#include <string_view>
#include <vector>

using namespace guitarcomposer::session;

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

TEST_CASE("three moods picked in one go are one undo step", "[moods]")
{
    constexpr std::string_view kChangeMood = "Change mood";
    History history;
    history.startPendingEdit(kChangeMood, PendingEditKind::KeptAtEnd);
    const auto pick = [&history](const std::string_view word)
    {
        history.changePendingEdit(
            PendingEditKind::KeptAtEnd, [word](Session& session)
            { session.sections.front().moods = toggledMoods(session.sections.front().moods, word); });
    };

    pick("calm");
    pick("hopeful");
    pick("warm");
    history.endPendingEdit(PendingEditKind::KeptAtEnd);

    CHECK(history.session().sections.front().moods == Moods{"calm", "hopeful", "warm"});
    CHECK(history.stepNames().undo == std::string(kChangeMood));
    history.undo();
    CHECK(history.session().sections.front().moods.empty());
    CHECK_FALSE(history.stepNames().undo.has_value());
}

TEST_CASE("valid moods skip unknown and repeated words and stop at three", "[moods]")
{
    CHECK(validMoods({"calm", "summery", "calm", "warm", "dark", "tense"}) == Moods{"calm", "warm", "dark"});
}
