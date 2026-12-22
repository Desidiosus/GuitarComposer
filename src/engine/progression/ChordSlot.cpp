// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/ChordSlot.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace guitarcomposer::progression
{

std::size_t Repeat::bodyEnd() const
{
    return startSlot + bodySlotCount;
}

std::size_t Repeat::endingStart(const std::size_t ending) const
{
    return std::ranges::fold_left(endings | std::views::take(ending) | std::views::transform(&Ending::slotCount),
                                  bodyEnd(), std::plus{});
}

std::size_t Repeat::endingEnd(const std::size_t ending) const
{
    return endingStart(ending + 1);
}

std::size_t Repeat::end() const
{
    return endingStart(endings.size());
}

std::optional<std::size_t> Repeat::endingForPass(const std::int32_t pass) const
{
    const auto found =
        std::ranges::find_if(endings, [pass](const Ending& ending) { return ending.passes.contains(pass); });
    if (found == endings.end())
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(found - endings.begin());
}

} // namespace guitarcomposer::progression
