// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/instrument/Profile.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::guitar;

TEST_CASE("toggling a chosen difficulty leaves it out", "[difficulty]")
{
    const auto chosen = DifficultySet::of({Difficulty::Easy, Difficulty::Hard});

    CHECK(chosen.toggledKeepingOne(Difficulty::Hard) == DifficultySet::of({Difficulty::Easy}));
}

TEST_CASE("toggling a difficulty that isn't chosen adds it", "[difficulty]")
{
    const auto chosen = DifficultySet::of({Difficulty::Easy});

    CHECK(chosen.toggledKeepingOne(Difficulty::VeryHard) ==
          DifficultySet::of({Difficulty::Easy, Difficulty::VeryHard}));
}

TEST_CASE("the last chosen difficulty stays chosen", "[difficulty]")
{
    const auto chosen = DifficultySet::of({Difficulty::Medium});

    CHECK(chosen.toggledKeepingOne(Difficulty::Medium) == chosen);
}
