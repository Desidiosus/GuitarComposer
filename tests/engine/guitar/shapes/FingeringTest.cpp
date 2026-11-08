// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/shapes/Fingering.h"

#include "engine/guitar/instrument/Profile.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <vector>

using namespace guitarcomposer::guitar;

namespace
{

Fingering fingered(const std::vector<std::int32_t>& frets, const std::int32_t maxFingers = kHandFingers)
{
    const auto fingering = fingerShape(Shape{frets}, maxFingers);
    REQUIRE(fingering.has_value());
    return *fingering;
}

} // namespace

TEST_CASE("open chords take one finger per fret", "[fingering]")
{
    CHECK(fingered({kMutedString, 3, 2, 0, 1, 0}).fingers == std::vector{0, 3, 2, 0, 1, 0});
    CHECK(fingered({0, 2, 2, 1, 0, 0}).fingers == std::vector{0, 2, 3, 1, 0, 0});
    CHECK(fingered({kMutedString, 0, 2, 2, 2, 0}).fingers == std::vector{0, 0, 1, 2, 3, 0});
    CHECK(fingered({kMutedString, 0, 2, 2, 2, 0}).barres.empty());
}

TEST_CASE("the index finger barres when four fingers are not enough", "[fingering]")
{
    const auto eShape = fingered({1, 3, 3, 2, 1, 1});
    CHECK(eShape.fingers == std::vector{1, 3, 4, 2, 1, 1});
    CHECK(eShape.barres == std::vector{Barre{.firstString = 0, .lastString = 5, .finger = 1}});
    CHECK(eShape.hasIndexBarre());

    const auto [fingers, barres] = fingered({kMutedString, 5, 4, 2, 3, 2});
    CHECK(fingers == std::vector{0, 4, 3, 1, 2, 1});
    CHECK(barres == std::vector{Barre{.firstString = 3, .lastString = 5, .finger = 1}});
}

TEST_CASE("an index barre that reaches the top string is preferred", "[fingering]")
{
    const auto [fingers, barres] = fingered({kMutedString, kMutedString, 3, 2, 1, 1});
    CHECK(fingers == std::vector{0, 0, 3, 2, 1, 1});
    CHECK(barres == std::vector{Barre{.firstString = 4, .lastString = 5, .finger = 1}});
}

TEST_CASE("a finger lies across adjacent strings when fingers run out", "[fingering]")
{
    const auto [fingers, barres] = fingered({kMutedString, 2, 1, 2, 2, 3});
    CHECK(fingers == std::vector{0, 2, 1, 3, 3, 4});
    CHECK(barres == std::vector{Barre{.firstString = 3, .lastString = 4, .finger = 3}});
    CHECK(fingered({kMutedString, kMutedString, 1, 3, 4, 4}).barres.empty());
}

TEST_CASE("a barre never stops an open string but may damp a muted one", "[fingering]")
{
    CHECK_FALSE(fingerShape(Shape{{1, 3, 0, 2, 1, 4}}, kHandFingers).has_value());

    const auto [fingers, barres] = fingered({1, 3, kMutedString, 2, 1, 4});
    CHECK(fingers == std::vector{1, 3, 0, 2, 1, 4});
    CHECK(barres == std::vector{Barre{.firstString = 0, .lastString = 4, .finger = 1}});
}

TEST_CASE("with fewer fingers allowed one finger lies across strings instead", "[fingering]")
{
    const auto threeFingers = fingered({kMutedString, 3, 5, 5, 5, kMutedString}, 3);
    CHECK(threeFingers.fingerCount() == 3);
    CHECK(threeFingers.fingers == std::vector{0, 1, 2, 3, 3, 0});
    CHECK(threeFingers.barres == std::vector{Barre{.firstString = 3, .lastString = 4, .finger = 3}});
}

TEST_CASE("shapes needing more fingers than allowed are rejected", "[fingering]")
{
    CHECK_FALSE(fingerShape(Shape{{1, 3, 5, 2, 4, kMutedString}}, kHandFingers).has_value());
    CHECK_FALSE(fingerShape(Shape{{kMutedString, 3, 2, 0, 1, 0}}, 2).has_value());
    CHECK(fingerShape(Shape{{kMutedString, kMutedString, 0, 2, 3, 2}}, 3).has_value());
}

TEST_CASE("an unfretted shape needs no fingers", "[fingering]")
{
    CHECK(fingered({0, 0, 0, 0}).fingerCount() == 0);
}
