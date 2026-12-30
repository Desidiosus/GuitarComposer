// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "SessionTestData.h"
#include "engine/progression/SectionEdit.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <optional>
#include <vector>

namespace testdata
{

using IndicesAfterEdit = std::vector<std::optional<std::size_t>>;

inline guitarcomposer::session::Section editedSection(const guitarcomposer::session::Section& section,
                                                      const guitarcomposer::progression::SectionEdit& edit,
                                                      const guitarcomposer::theory::Meter& songMeter = kCommonTime)
{
    auto result = applyEdit(section, edit, songMeter);
    REQUIRE(result.outcome == guitarcomposer::progression::EditOutcome::Changed);
    return result.section;
}

inline void checkRejected(const guitarcomposer::session::Section& section,
                          const guitarcomposer::progression::SectionEdit& edit,
                          const guitarcomposer::theory::Meter& songMeter = kCommonTime)
{
    const auto result = applyEdit(section, edit, songMeter);
    CHECK(result.outcome == guitarcomposer::progression::EditOutcome::Rejected);
    CHECK(result.section == section);
}

inline void checkUnchanged(const guitarcomposer::session::Section& section,
                           const guitarcomposer::progression::SectionEdit& edit)
{
    const auto result = applyEdit(section, edit, kCommonTime);
    CHECK(result.outcome == guitarcomposer::progression::EditOutcome::Unchanged);
    CHECK(result.section == section);
}

inline IndicesAfterEdit indicesAfterEdit(const guitarcomposer::session::Section& section,
                                         const guitarcomposer::progression::SectionEdit& edit)
{
    const auto changes = applyEdit(section, edit, kCommonTime).changes;
    IndicesAfterEdit indices;
    for (std::size_t slot = 0; slot < section.slots.size(); ++slot)
    {
        indices.push_back(changes.indexAfterEdit(slot));
    }
    return indices;
}

} // namespace testdata
