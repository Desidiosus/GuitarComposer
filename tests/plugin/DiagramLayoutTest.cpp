// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/DiagramLayout.h"

#include <catch2/catch_test_macros.hpp>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;

TEST_CASE("shapes near the nut are drawn from the first fret", "[diagram]")
{
    const auto [baseFret, rows] = diagramLayout(guitar::Shape{{guitar::kMutedString, 3, 2, 0, 1, 0}});
    CHECK(baseFret == 1);
    CHECK(rows == 4);
    CHECK(diagramLayout(guitar::Shape{{guitar::kMutedString, guitar::kMutedString, 1, 3, 4, 4}}).baseFret ==
          1);
    CHECK(diagramLayout(guitar::Shape{{0, 0, 0, 0}}).baseFret == 1);
}

TEST_CASE("shapes up the neck start at their lowest fret", "[diagram]")
{
    const auto [baseFret, rows] = diagramLayout(guitar::Shape{{8, 10, 10, 9, 8, 8}});
    CHECK(baseFret == 8);
    CHECK(rows == 4);
    CHECK(diagramLayout(guitar::Shape{{guitar::kMutedString, 3, 5, 5, 5, guitar::kMutedString}}).baseFret ==
          3);
}

TEST_CASE("wide shapes get more rows", "[diagram]")
{
    const auto [baseFret, rows] = diagramLayout(guitar::Shape{{0, 7, 6, 4, 8, 0}});
    CHECK(baseFret == 4);
    CHECK(rows == 5);
}
