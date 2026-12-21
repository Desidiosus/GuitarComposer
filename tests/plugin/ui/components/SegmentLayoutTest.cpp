// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/SegmentLayout.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <vector>

using namespace guitarcomposer::plugin;

TEST_CASE("segments as wide as their words keep their widths", "[segments]")
{
    CHECK(segmentWidths({40, 70, 55}, 165) == std::vector<std::int32_t>{40, 70, 55});
}

TEST_CASE("segments share the extra width equally", "[segments]")
{
    CHECK(segmentWidths({40, 70}, 140) == std::vector<std::int32_t>{55, 85});
}

namespace
{

std::vector<std::int32_t> extraWidths(const std::vector<std::int32_t>& contentWidths, const std::int32_t width)
{
    const auto widths = segmentWidths(contentWidths, width);
    REQUIRE(std::reduce(widths.begin(), widths.end()) == width);
    std::vector<std::int32_t> extras;
    for (std::size_t index = 0; index < widths.size(); ++index)
    {
        extras.push_back(widths[index] - contentWidths[index]);
    }
    return extras;
}

} // namespace

TEST_CASE("segments fill the whole width when it doesn't split evenly", "[segments]")
{
    for (const auto extra : extraWidths({40, 70, 55}, 170))
    {
        CHECK((extra == 1 || extra == 2));
    }
}

TEST_CASE("segments in a narrow field give up width equally", "[segments]")
{
    for (const auto extra : extraWidths({40, 70, 55}, 160))
    {
        CHECK((extra == -2 || extra == -1));
    }
}
