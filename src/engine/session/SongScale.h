// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/session/Session.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/scales/Scale.h"
#include "engine/theory/scales/ScaleFinder.h"

#include <optional>
#include <span>

namespace guitarcomposer::session
{

/// Empty \p sections means every section.
theory::ScaleInput scaleInputOf(const Session& session, std::span<const SectionId> sections,
                                const theory::Catalogue& catalogue);

std::optional<theory::Scale> detectedScale(const theory::ScaleInput& input, const theory::Catalogue& catalogue);

std::optional<theory::Scale> songScale(const Session& session, const theory::Catalogue& catalogue);

} // namespace guitarcomposer::session
