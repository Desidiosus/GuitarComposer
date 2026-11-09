// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/data/LoadError.h"
#include "engine/data/LoadFailure.h"

#include <expected>
#include <type_traits>

namespace guitarcomposer::data
{

/// Proof that code runs inside `load`, which turns every `LoadFailure` into a `LoadError`.
/// Readers require one so that a failed read can never escape as an exception.
class LoadScope
{
  public:
    LoadScope(const LoadScope&) = delete;
    LoadScope& operator=(const LoadScope&) = delete;

  private:
    LoadScope() = default;

    template <typename Read> friend auto load(const Read& read);
};

template <typename Read> auto load(const Read& read)
{
    using Loaded = std::expected<std::invoke_result_t<const Read&, const LoadScope&>, LoadError>;
    try
    {
        return Loaded(read(LoadScope{}));
    }
    catch (const LoadFailure& failure)
    {
        return Loaded(std::unexpect, failure.error());
    }
}

} // namespace guitarcomposer::data
