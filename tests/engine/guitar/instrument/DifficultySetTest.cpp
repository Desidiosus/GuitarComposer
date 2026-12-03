// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/instrument/Profile.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer::guitar;

TEST_CASE("Toggling a chosen difficulty leaves it out")
{
    const auto chosen = DifficultySet::of({Difficulty::Easy, Difficulty::Hard});

    CHECK(chosen.toggled(Difficulty::Hard) == DifficultySet::of({Difficulty::Easy}));
}

TEST_CASE("Toggling a difficulty that isn't chosen adds it")
{
    const auto chosen = DifficultySet::of({Difficulty::Easy});

    CHECK(chosen.toggled(Difficulty::VeryHard) == DifficultySet::of({Difficulty::Easy, Difficulty::VeryHard}));
}

TEST_CASE("The last chosen difficulty stays chosen")
{
    const auto chosen = DifficultySet::of({Difficulty::Medium});

    CHECK(chosen.toggled(Difficulty::Medium) == chosen);
}
