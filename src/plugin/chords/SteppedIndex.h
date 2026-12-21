// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/pitch/Arithmetic.h"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace guitarcomposer::plugin
{

/// \p count must be above zero.
inline std::size_t steppedIndex(const std::optional<std::size_t> index, const std::int32_t step,
                                const std::size_t count)
{
    if (!index)
    {
        return step > 0 ? 0 : count - 1;
    }
    return static_cast<std::size_t>(
        theory::positiveModulo(static_cast<std::int32_t>(*index) + step, static_cast<std::int32_t>(count)));
}

} // namespace guitarcomposer::plugin
