// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/pitch/PitchClassSet.h"

#include "engine/theory/Constants.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <vector>

using namespace guitarcomposer::theory;

TEST_CASE("pitch-class sets store pitch classes as a 12-bit mask", "[pcset]")
{
    const auto major = PitchClassSet::of({0, 4, 7});
    CHECK(major.mask() == 0b000010010001);
    CHECK(major.size() == 3);
    CHECK(major.contains(4));
    CHECK_FALSE(major.contains(3));
    CHECK(PitchClassSet::of({kSemitonesPerOctave, -1}) == PitchClassSet::of({0, 11}));
    CHECK(PitchClassSet().empty());
}

TEST_CASE("pitch-class sets transpose with wrap-around", "[pcset]")
{
    const auto major = PitchClassSet::of({0, 4, 7});
    CHECK(major.transposed(2) == PitchClassSet::of({2, 6, 9}));
    CHECK(major.transposed(-1) == PitchClassSet::of({11, 3, 6}));
    CHECK(major.transposed(kSemitonesPerOctave) == major);
}

TEST_CASE("pitch-class sets support subset and union and intersection and distance", "[pcset]")
{
    const auto major = PitchClassSet::of({0, 4, 7});
    const auto minor = PitchClassSet::of({0, 3, 7});
    const auto majorSeventh = PitchClassSet::of({0, 4, 7, 11});

    CHECK(major.isSubsetOf(majorSeventh));
    CHECK_FALSE(majorSeventh.isSubsetOf(major));
    CHECK((major | minor) == PitchClassSet::of({0, 3, 4, 7}));
    CHECK((major & minor) == PitchClassSet::of({0, 7}));
    CHECK(major.distance(minor) == 2);
    CHECK(major.with(11) == majorSeventh);
    CHECK(majorSeventh.without(11) == major);
    CHECK(majorSeventh.pitchClasses() == std::vector<std::int32_t>{0, 4, 7, 11});
}
